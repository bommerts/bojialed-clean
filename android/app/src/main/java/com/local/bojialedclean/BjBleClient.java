package com.local.bojialedclean;

import android.annotation.SuppressLint;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothGatt;
import android.bluetooth.BluetoothGattCallback;
import android.bluetooth.BluetoothGattCharacteristic;
import android.bluetooth.BluetoothGattService;
import android.bluetooth.BluetoothManager;
import android.bluetooth.BluetoothProfile;
import android.bluetooth.BluetoothStatusCodes;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanResult;
import android.bluetooth.le.ScanSettings;
import android.content.Context;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

@SuppressLint("MissingPermission")
public final class BjBleClient {

    public static final class DeviceEntry {
        public final String address;
        public String name;
        public int rssi;

        public DeviceEntry(String address, String name, int rssi) {
            this.address = address;
            this.name = name;
            this.rssi = rssi;
        }
    }

    public interface Listener {
        void onDevicesChanged(List<DeviceEntry> devices);
        void onConnectionStateChanged(boolean connected, boolean connecting, String statusText);
        void onScanStateChanged(boolean scanning);
    }

    private final Context appContext;
    private final Listener listener;
    private final Handler mainHandler = new Handler(Looper.getMainLooper());
    private final BluetoothAdapter adapter;

    private final Map<String, DeviceEntry> discovered = new LinkedHashMap<>();
    private boolean showAllDevices = false;
    private boolean scanning = false;

    private BluetoothGatt gatt;
    private BluetoothGattCharacteristic writeChar;
    private boolean connected = false;
    private boolean connecting = false;
    private String connectedLabel = "";

    private long lastCoalescableWriteMs = 0L;
    private byte[] pendingCoalescable = null;
    private final Runnable flushCoalescable = new Runnable() {
        @Override
        public void run() {
            byte[] data = pendingCoalescable;
            pendingCoalescable = null;
            if (data != null) {
                writeNow(data);
            }
        }
    };

    private final ScanCallback scanCallback = new ScanCallback() {
        @Override
        public void onScanResult(int callbackType, ScanResult result) {
            if (result == null || result.getDevice() == null) {
                return;
            }
            BluetoothDevice dev = result.getDevice();
            String addr = dev.getAddress();
            if (addr == null) {
                return;
            }
            String name = dev.getName();
            if ((name == null || name.isEmpty()) && result.getScanRecord() != null) {
                name = result.getScanRecord().getDeviceName();
            }
            if (!showAllDevices && !BjProtocol.isBojiaLedName(name)) {
                return;
            }
            String displayName = (name != null && !name.isEmpty()) ? name : "(Unnamed BLE)";
            int rssi = result.getRssi();

            mainHandler.post(() -> {
                DeviceEntry existing = discovered.get(addr);
                boolean changed = false;
                if (existing == null) {
                    if (discovered.size() < 64) {
                        discovered.put(addr, new DeviceEntry(addr, displayName, rssi));
                        changed = true;
                    }
                } else {
                    existing.rssi = rssi;
                    if (!existing.name.equals(displayName) && !displayName.equals("(Unnamed BLE)")) {
                        existing.name = displayName;
                        changed = true;
                    }
                }
                if (changed) {
                    notifyDevices();
                }
            });
        }

        @Override
        public void onScanFailed(int errorCode) {
            mainHandler.post(() -> {
                scanning = false;
                listener.onScanStateChanged(false);
                listener.onConnectionStateChanged(connected, connecting, "BLE scan failed (code " + errorCode + ")");
            });
        }
    };

    private final BluetoothGattCallback gattCallback = new BluetoothGattCallback() {
        @Override
        public void onConnectionStateChange(BluetoothGatt g, int status, int newState) {
            if (newState == BluetoothProfile.STATE_CONNECTED && status == BluetoothGatt.GATT_SUCCESS) {
                mainHandler.post(() ->
                        listener.onConnectionStateChanged(false, true, "Discovering LED service..."));
                g.discoverServices();
            } else {
                mainHandler.post(() -> {
                    closeGattInternal();
                    listener.onConnectionStateChanged(false, false,
                            status == BluetoothGatt.GATT_SUCCESS
                                    ? "Disconnected"
                                    : "Disconnected (status " + status + ")");
                });
            }
        }

        @Override
        public void onServicesDiscovered(BluetoothGatt g, int status) {
            if (status != BluetoothGatt.GATT_SUCCESS) {
                mainHandler.post(() -> {
                    closeGattInternal();
                    listener.onConnectionStateChanged(false, false, "Service discovery failed");
                });
                return;
            }
            BluetoothGattService svc = g.getService(BjProtocol.SERVICE_UUID);
            BluetoothGattCharacteristic ch = (svc != null) ? svc.getCharacteristic(BjProtocol.CHAR_UUID) : null;
            if (ch == null) {
                mainHandler.post(() -> {
                    closeGattInternal();
                    listener.onConnectionStateChanged(false, false, "LED characteristic 0xEE01 not found");
                });
                return;
            }
            mainHandler.post(() -> {
                writeChar = ch;
                connected = true;
                connecting = false;
                listener.onConnectionStateChanged(true, false, "Connected to " + connectedLabel);
                writeNow(BjProtocol.syncCurrentLocalTime());
            });
        }
    };

    public BjBleClient(Context context, Listener listener) {
        this.appContext = context.getApplicationContext();
        this.listener = listener;
        BluetoothManager mgr = (BluetoothManager) appContext.getSystemService(Context.BLUETOOTH_SERVICE);
        this.adapter = (mgr != null) ? mgr.getAdapter() : null;
    }

    public boolean isBluetoothReady() {
        return adapter != null && adapter.isEnabled();
    }

    public boolean isScanning() {
        return scanning;
    }

    public boolean isConnected() {
        return connected;
    }

    public boolean isConnecting() {
        return connecting;
    }

    public void startScan(boolean showAll) {
        stopScan();
        if (!isBluetoothReady()) {
            listener.onConnectionStateChanged(connected, connecting, "Turn on Bluetooth first");
            return;
        }
        BluetoothLeScanner scanner = adapter.getBluetoothLeScanner();
        if (scanner == null) {
            listener.onConnectionStateChanged(connected, connecting, "BLE scanner unavailable");
            return;
        }
        showAllDevices = showAll;
        discovered.clear();
        notifyDevices();

        ScanSettings settings = new ScanSettings.Builder()
                .setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY)
                .build();
        try {
            scanner.startScan(null, settings, scanCallback);
            scanning = true;
            listener.onScanStateChanged(true);
            listener.onConnectionStateChanged(connected, connecting,
                    showAll ? "Scanning all BLE devices..." : "Scanning for BJ_LED strips...");
        } catch (SecurityException e) {
            listener.onConnectionStateChanged(connected, connecting, "Bluetooth permission required");
        }
    }

    public void stopScan() {
        if (!scanning) {
            return;
        }
        scanning = false;
        try {
            BluetoothLeScanner scanner = (adapter != null) ? adapter.getBluetoothLeScanner() : null;
            if (scanner != null) {
                scanner.stopScan(scanCallback);
            }
        } catch (Exception ignored) {
        }
        listener.onScanStateChanged(false);
    }

    public void connect(String address, String name) {
        stopScan();
        if (!isBluetoothReady()) {
            listener.onConnectionStateChanged(false, false, "Turn on Bluetooth first");
            return;
        }
        closeGattInternal();
        try {
            BluetoothDevice dev = adapter.getRemoteDevice(address);
            connectedLabel = (name != null && !name.isEmpty()) ? name + " (" + address + ")" : address;
            connecting = true;
            connected = false;
            listener.onConnectionStateChanged(false, true, "Connecting to " + connectedLabel + "...");
            gatt = dev.connectGatt(appContext, false, gattCallback, BluetoothDevice.TRANSPORT_LE);
        } catch (Exception e) {
            closeGattInternal();
            listener.onConnectionStateChanged(false, false, "Connect error: " + e.getMessage());
        }
    }

    public void disconnect() {
        closeGattInternal();
        listener.onConnectionStateChanged(false, false, "Disconnected");
    }

    public void send(byte[] packet, boolean coalescable) {
        if (!connected || gatt == null || writeChar == null || packet == null) {
            return;
        }
        if (!coalescable) {
            mainHandler.removeCallbacks(flushCoalescable);
            pendingCoalescable = null;
            writeNow(packet);
            return;
        }
        long now = System.currentTimeMillis();
        long elapsed = now - lastCoalescableWriteMs;
        if (elapsed >= 40L) {
            mainHandler.removeCallbacks(flushCoalescable);
            pendingCoalescable = null;
            lastCoalescableWriteMs = now;
            writeNow(packet);
        } else {
            pendingCoalescable = packet;
            mainHandler.removeCallbacks(flushCoalescable);
            mainHandler.postDelayed(flushCoalescable, 40L - elapsed);
        }
    }

    private void writeNow(byte[] packet) {
        if (gatt == null || writeChar == null) {
            return;
        }
        try {
            if (Build.VERSION.SDK_INT >= 33) {
                int res = gatt.writeCharacteristic(
                        writeChar, packet, BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE);
                if (res != BluetoothStatusCodes.SUCCESS) {
                    gatt.writeCharacteristic(
                            writeChar, packet, BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT);
                }
            } else {
                writeChar.setWriteType(BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE);
                writeChar.setValue(packet);
                gatt.writeCharacteristic(writeChar);
            }
        } catch (Exception ignored) {
        }
    }

    private void closeGattInternal() {
        mainHandler.removeCallbacks(flushCoalescable);
        pendingCoalescable = null;
        connected = false;
        connecting = false;
        writeChar = null;
        if (gatt != null) {
            try {
                gatt.disconnect();
            } catch (Exception ignored) {
            }
            try {
                gatt.close();
            } catch (Exception ignored) {
            }
            gatt = null;
        }
    }

    private void notifyDevices() {
        listener.onDevicesChanged(new ArrayList<>(discovered.values()));
    }

    public void shutdown() {
        stopScan();
        closeGattInternal();
    }
}
