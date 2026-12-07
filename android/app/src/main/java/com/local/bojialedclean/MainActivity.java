package com.local.bojialedclean;

import android.Manifest;
import android.app.Activity;
import android.app.TimePickerDialog;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.content.res.Configuration;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Bundle;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.Spinner;
import android.widget.Switch;
import android.widget.TextView;
import android.widget.Toast;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

public final class MainActivity extends Activity implements BjBleClient.Listener {

    private static final int REQ_BLE_PERMS = 1001;
    private static final String PREFS_NAME = "bojialed_clean_prefs";

    private static final int THEME_SYSTEM = 0;
    private static final int THEME_LIGHT = 1;
    private static final int THEME_DARK = 2;

    private static final int COL_ON = 0xFF16A34A;
    private static final int COL_OFF = 0xFFDC2626;

    /* Active theme palette */
    private boolean isDarkTheme = true;
    private int colBg;
    private int colCard;
    private int colBorder;
    private int colAccent;
    private int colAccentText;
    private int colMutedBtn;
    private int colText;
    private int colSubtext;

    private static final class Preset {
        final String label;
        final int r, g, b, w;
        Preset(String label, int r, int g, int b, int w) {
            this.label = label;
            this.r = r;
            this.g = g;
            this.b = b;
            this.w = w;
        }
    }

    private static final Preset[] PRESETS = new Preset[] {
            new Preset("Red", 255, 0, 0, 0),
            new Preset("Orange", 255, 90, 0, 0),
            new Preset("Yellow", 255, 210, 0, 0),
            new Preset("Green", 0, 255, 0, 0),
            new Preset("Cyan", 0, 255, 255, 0),
            new Preset("Blue", 0, 60, 255, 0),
            new Preset("Purple", 180, 0, 255, 0),
            new Preset("Warm W", 255, 160, 60, 255),
            new Preset("Cool W", 255, 255, 255, 255)
    };

    private static final String[] DAY_LABELS = new String[] {
            "M", "T", "W", "T", "F", "S", "S"
    };

    private static final class TimerSlot {
        boolean enabled;
        boolean turnOn;
        int hour;
        int minute;
        int daysMask;
    }

    private BjBleClient ble;
    private SharedPreferences prefs;

    /* State */
    private final List<BjBleClient.DeviceEntry> deviceList = new ArrayList<>();
    private String lastMac = "";
    private String lastName = "";
    private String pendingMac = "";
    private String pendingName = "";
    private boolean showAllBle = false;
    private boolean autoConnect = false;
    private int themeMode = THEME_SYSTEM;

    private int curR = 255, curG = 180, curB = 80, curW = 0, curBright = 100;
    private int curMode = 0, curSpeed = 5;
    private int selectedTimer = 0;
    private final TimerSlot[] timers = new TimerSlot[BjProtocol.TIMER_COUNT];
    private boolean suppressUi = false;

    /* Views */
    private Spinner spnTheme;
    private TextView txtStatus;
    private Button btnScan;
    private CheckBox chkAutoConnect;
    private CheckBox chkShowAll;
    private Spinner spnDevices;
    private Button btnConnect;
    private Button btnForget;

    private Button btnPowerOn;
    private Button btnPowerOff;
    private View viewPreview;
    private SeekBar seekR, seekG, seekB, seekW, seekBright;
    private TextView lblR, lblG, lblB, lblW, lblBright;
    private final List<View> presetButtons = new ArrayList<>();

    private Spinner spnMode;
    private SeekBar seekSpeed;
    private TextView lblSpeed;
    private Button btnApplyMode;
    private Button btnStopMode;

    private Spinner spnTimerSlot;
    private Switch swTimerEn;
    private Spinner spnTimerAction;
    private Button btnTimerTime;
    private final Button[] dayButtons = new Button[7];
    private Button btnSyncClock;
    private Button btnSaveTimer;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        prefs = getSharedPreferences(PREFS_NAME, MODE_PRIVATE);
        loadState();
        resolveThemePalette();
        applySystemBarColors();

        ble = new BjBleClient(this, this);
        setContentView(buildRootLayout());
        syncColorUi();
        loadTimerSlotToUi(0);
        rebuildDeviceSpinner();
        updateControlEnabled(false, false);

        if (hasBlePermissions()) {
            ble.startScan(showAllBle);
            if (autoConnect && !lastMac.isEmpty()) {
                pendingMac = lastMac;
                pendingName = lastName;
                ble.connect(lastMac, lastName);
            }
        } else {
            requestBlePermissions();
        }
    }

    @Override
    protected void onDestroy() {
        saveState();
        if (ble != null) {
            ble.shutdown();
        }
        super.onDestroy();
    }

    private void resolveThemePalette() {
        if (themeMode == THEME_DARK) {
            isDarkTheme = true;
        } else if (themeMode == THEME_LIGHT) {
            isDarkTheme = false;
        } else {
            int nightFlags = getResources().getConfiguration().uiMode & Configuration.UI_MODE_NIGHT_MASK;
            isDarkTheme = (nightFlags == Configuration.UI_MODE_NIGHT_YES);
        }

        if (isDarkTheme) {
            colBg = 0xFF12151C;
            colCard = 0xFF1C212C;
            colBorder = 0xFF2B3344;
            colAccent = 0xFF38BDF8;
            colAccentText = 0xFF0F172A;
            colMutedBtn = 0xFF283142;
            colText = 0xFFF1F5F9;
            colSubtext = 0xFF94A3B8;
        } else {
            colBg = 0xFFF1F5F9;
            colCard = 0xFFFFFFFF;
            colBorder = 0xFFCBD5E1;
            colAccent = 0xFF0284C7;
            colAccentText = 0xFFFFFFFF;
            colMutedBtn = 0xFFE2E8F0;
            colText = 0xFF0F172A;
            colSubtext = 0xFF475569;
        }
    }

    private void applySystemBarColors() {
        Window win = getWindow();
        if (win == null) return;
        win.setStatusBarColor(colBg);
        win.setNavigationBarColor(colBg);
        if (Build.VERSION.SDK_INT >= 30) {
            WindowInsetsController ctrl = win.getInsetsController();
            if (ctrl != null) {
                int mask = WindowInsetsController.APPEARANCE_LIGHT_STATUS_BARS
                        | WindowInsetsController.APPEARANCE_LIGHT_NAVIGATION_BARS;
                ctrl.setSystemBarsAppearance(isDarkTheme ? 0 : mask, mask);
            }
        }
    }

    /* ---------------------------------------------------------------------
     * Persistence (strictly bounded fixed keys in SharedPreferences)
     * --------------------------------------------------------------------- */
    private void loadState() {
        lastMac = prefs.getString("last_mac", "");
        lastName = prefs.getString("last_name", "");
        showAllBle = prefs.getBoolean("show_all", false);
        autoConnect = prefs.getBoolean("auto_connect", false);
        themeMode = prefs.getInt("theme_mode", THEME_SYSTEM);
        curR = prefs.getInt("r", 255);
        curG = prefs.getInt("g", 180);
        curB = prefs.getInt("b", 80);
        curW = prefs.getInt("w", 0);
        curBright = prefs.getInt("bright", 100);
        curMode = prefs.getInt("mode", 0);
        curSpeed = prefs.getInt("speed", 5);

        for (int i = 0; i < BjProtocol.TIMER_COUNT; i++) {
            TimerSlot t = new TimerSlot();
            t.enabled = prefs.getBoolean("t" + i + "_en", false);
            t.turnOn = prefs.getBoolean("t" + i + "_on", (i % 2 == 0));
            t.hour = prefs.getInt("t" + i + "_hh", (i % 2 == 0) ? 8 : 23);
            t.minute = prefs.getInt("t" + i + "_mm", 0);
            t.daysMask = prefs.getInt("t" + i + "_days", 0x7F);
            timers[i] = t;
        }
    }

    private void saveState() {
        SharedPreferences.Editor ed = prefs.edit();
        ed.putString("last_mac", lastMac);
        ed.putString("last_name", lastName);
        ed.putBoolean("show_all", showAllBle);
        ed.putBoolean("auto_connect", autoConnect);
        ed.putInt("theme_mode", themeMode);
        ed.putInt("r", curR);
        ed.putInt("g", curG);
        ed.putInt("b", curB);
        ed.putInt("w", curW);
        ed.putInt("bright", curBright);
        ed.putInt("mode", curMode);
        ed.putInt("speed", curSpeed);
        for (int i = 0; i < BjProtocol.TIMER_COUNT; i++) {
            TimerSlot t = timers[i];
            ed.putBoolean("t" + i + "_en", t.enabled);
            ed.putBoolean("t" + i + "_on", t.turnOn);
            ed.putInt("t" + i + "_hh", t.hour);
            ed.putInt("t" + i + "_mm", t.minute);
            ed.putInt("t" + i + "_days", t.daysMask & 0x7F);
        }
        ed.apply();
    }

    /* ---------------------------------------------------------------------
     * Runtime BLE permissions
     * --------------------------------------------------------------------- */
    private boolean hasBlePermissions() {
        if (Build.VERSION.SDK_INT >= 31) {
            return checkSelfPermission(Manifest.permission.BLUETOOTH_SCAN) == PackageManager.PERMISSION_GRANTED
                    && checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT) == PackageManager.PERMISSION_GRANTED;
        }
        return checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) == PackageManager.PERMISSION_GRANTED;
    }

    private void requestBlePermissions() {
        if (Build.VERSION.SDK_INT >= 31) {
            requestPermissions(new String[] {
                    Manifest.permission.BLUETOOTH_SCAN,
                    Manifest.permission.BLUETOOTH_CONNECT
            }, REQ_BLE_PERMS);
        } else {
            requestPermissions(new String[] {
                    Manifest.permission.ACCESS_FINE_LOCATION
            }, REQ_BLE_PERMS);
        }
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (requestCode == REQ_BLE_PERMS && hasBlePermissions()) {
            ble.startScan(showAllBle);
            if (autoConnect && !lastMac.isEmpty()) {
                pendingMac = lastMac;
                pendingName = lastName;
                ble.connect(lastMac, lastName);
            }
        } else if (requestCode == REQ_BLE_PERMS) {
            txtStatus.setText("Bluetooth permission denied. Grant permission to scan.");
        }
    }

    /* ---------------------------------------------------------------------
     * BLE callbacks
     * --------------------------------------------------------------------- */
    @Override
    public void onDevicesChanged(List<BjBleClient.DeviceEntry> devices) {
        deviceList.clear();
        deviceList.addAll(devices);
        rebuildDeviceSpinner();
    }

    @Override
    public void onConnectionStateChanged(boolean connected, boolean connecting, String statusText) {
        if (connected && !pendingMac.isEmpty()) {
            lastMac = pendingMac;
            lastName = pendingName;
            pendingMac = "";
            pendingName = "";
            saveState();
        }
        txtStatus.setText(statusText);
        updateControlEnabled(connected, connecting);
    }

    @Override
    public void onScanStateChanged(boolean scanning) {
        btnScan.setText(scanning ? "Stop" : "Scan");
    }

    /* ---------------------------------------------------------------------
     * UI Construction (cohesive Light/Dark/System card design)
     * --------------------------------------------------------------------- */
    private int dp(int v) {
        return Math.round(TypedValue.applyDimension(
                TypedValue.COMPLEX_UNIT_DIP, v, getResources().getDisplayMetrics()));
    }

    private GradientDrawable roundedBox(int fillColor, int strokeColor, int radiusDp) {
        GradientDrawable gd = new GradientDrawable();
        gd.setColor(fillColor);
        gd.setCornerRadius(dp(radiusDp));
        if (strokeColor != 0) {
            gd.setStroke(dp(1), strokeColor);
        }
        return gd;
    }

    private ArrayAdapter<String> makeThemedAdapter(List<String> items) {
        return new ArrayAdapter<String>(this, android.R.layout.simple_spinner_item, items) {
            @Override
            public View getView(int position, View convertView, ViewGroup parent) {
                View v = super.getView(position, convertView, parent);
                if (v instanceof TextView) {
                    ((TextView) v).setTextColor(colText);
                }
                return v;
            }

            @Override
            public View getDropDownView(int position, View convertView, ViewGroup parent) {
                View v = super.getDropDownView(position, convertView, parent);
                v.setBackgroundColor(colCard);
                if (v instanceof TextView) {
                    TextView tv = (TextView) v;
                    tv.setTextColor(colText);
                    tv.setPadding(dp(12), dp(10), dp(12), dp(10));
                }
                return v;
            }
        };
    }

    private ArrayAdapter<String> makeThemedAdapter(String[] items) {
        List<String> list = new ArrayList<>();
        for (String s : items) list.add(s);
        return makeThemedAdapter(list);
    }

    private LinearLayout makeCard(String title) {
        LinearLayout card = new LinearLayout(this);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setBackground(roundedBox(colCard, colBorder, 12));
        int p = dp(14);
        card.setPadding(p, p, p, p);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.bottomMargin = dp(12);
        card.setLayoutParams(lp);

        TextView header = new TextView(this);
        header.setText(title);
        header.setTextColor(colText);
        header.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        header.setTypeface(Typeface.DEFAULT_BOLD);
        LinearLayout.LayoutParams hlp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        hlp.bottomMargin = dp(10);
        header.setLayoutParams(hlp);
        card.addView(header);
        return card;
    }

    private Button makeButton(String text, int bgColor, int textColor) {
        Button b = new Button(this);
        b.setText(text);
        b.setAllCaps(false);
        b.setTextColor(textColor);
        b.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14);
        b.setBackground(roundedBox(bgColor, 0, 8));
        b.setMinHeight(dp(42));
        b.setMinimumHeight(dp(42));
        b.setPadding(dp(12), dp(6), dp(12), dp(6));
        return b;
    }

    private View buildRootLayout() {
        ScrollView scroll = new ScrollView(this);
        scroll.setBackgroundColor(colBg);
        scroll.setFillViewport(true);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        final int pad = dp(14);
        root.setPadding(pad, pad, pad, pad);

        scroll.setOnApplyWindowInsetsListener((v, insets) -> {
            int top;
            int bottom;
            if (Build.VERSION.SDK_INT >= 30) {
                android.graphics.Insets bars = insets.getInsets(WindowInsets.Type.systemBars());
                top = bars.top;
                bottom = bars.bottom;
            } else {
                top = insets.getSystemWindowInsetTop();
                bottom = insets.getSystemWindowInsetBottom();
            }
            root.setPadding(pad, pad + top, pad, pad + bottom);
            return insets;
        });

        /* Header row: title + theme switcher */
        LinearLayout headRow = new LinearLayout(this);
        headRow.setOrientation(LinearLayout.HORIZONTAL);
        headRow.setGravity(Gravity.CENTER_VERTICAL);

        TextView appTitle = new TextView(this);
        appTitle.setText("BojiaLed Clean 1.0");
        appTitle.setTextColor(colText);
        appTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 20);
        appTitle.setTypeface(Typeface.DEFAULT_BOLD);
        appTitle.setLayoutParams(new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        spnTheme = new Spinner(this);
        spnTheme.setBackground(roundedBox(colMutedBtn, colBorder, 8));
        spnTheme.setPadding(dp(6), dp(4), dp(6), dp(4));
        spnTheme.setAdapter(makeThemedAdapter(new String[] { "System", "Light", "Dark" }));
        spnTheme.setSelection(Math.max(0, Math.min(2, themeMode)));
        spnTheme.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(AdapterView<?> parent, View view, int pos, long id) {
                if (pos != themeMode) {
                    themeMode = pos;
                    saveState();
                    recreate();
                }
            }
            @Override
            public void onNothingSelected(AdapterView<?> parent) {}
        });

        headRow.addView(appTitle);
        headRow.addView(spnTheme);
        root.addView(headRow);

        TextView subTitle = new TextView(this);
        subTitle.setText("Direct Bluetooth LED strip controller (zero ads, offline)");
        subTitle.setTextColor(colSubtext);
        subTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        LinearLayout.LayoutParams stLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        stLp.topMargin = dp(2);
        stLp.bottomMargin = dp(12);
        subTitle.setLayoutParams(stLp);
        root.addView(subTitle);

        root.addView(buildDeviceCard());
        root.addView(buildPowerColorCard());
        root.addView(buildEffectsCard());
        root.addView(buildTimersCard());

        scroll.addView(root);
        return scroll;
    }

    private LinearLayout buildDeviceCard() {
        LinearLayout card = makeCard("Bluetooth Device");

        txtStatus = new TextView(this);
        txtStatus.setText("Ready. Tap Scan to find your BJ_LED strip.");
        txtStatus.setTextColor(colAccent);
        txtStatus.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        LinearLayout.LayoutParams sLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        sLp.bottomMargin = dp(8);
        txtStatus.setLayoutParams(sLp);
        card.addView(txtStatus);

        spnDevices = new Spinner(this);
        spnDevices.setBackground(roundedBox(colMutedBtn, colBorder, 8));
        spnDevices.setPadding(dp(8), dp(8), dp(8), dp(8));
        LinearLayout.LayoutParams spLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        spLp.bottomMargin = dp(10);
        spnDevices.setLayoutParams(spLp);
        card.addView(spnDevices);

        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        btnScan = makeButton("Scan", colMutedBtn, colText);
        LinearLayout.LayoutParams b1Lp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        b1Lp.rightMargin = dp(6);
        btnScan.setLayoutParams(b1Lp);
        btnScan.setOnClickListener(v -> {
            if (!hasBlePermissions()) {
                requestBlePermissions();
                return;
            }
            if (ble.isScanning()) {
                ble.stopScan();
            } else {
                ble.startScan(showAllBle);
            }
        });

        btnConnect = makeButton("Connect", colAccent, colAccentText);
        LinearLayout.LayoutParams b2Lp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1.3f);
        b2Lp.rightMargin = dp(6);
        btnConnect.setLayoutParams(b2Lp);
        btnConnect.setOnClickListener(v -> {
            if (!hasBlePermissions()) {
                requestBlePermissions();
                return;
            }
            if (ble.isConnected()) {
                ble.disconnect();
                return;
            }
            int idx = spnDevices.getSelectedItemPosition();
            if (idx >= 0 && idx < deviceList.size()) {
                BjBleClient.DeviceEntry d = deviceList.get(idx);
                pendingMac = d.address;
                pendingName = d.name;
                ble.connect(d.address, d.name);
            } else {
                Toast.makeText(this, "No device selected. Tap Scan first.", Toast.LENGTH_SHORT).show();
            }
        });

        btnForget = makeButton("Forget", colMutedBtn, colText);
        LinearLayout.LayoutParams b3Lp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 0.9f);
        btnForget.setLayoutParams(b3Lp);
        btnForget.setOnClickListener(v -> {
            lastMac = "";
            lastName = "";
            pendingMac = "";
            pendingName = "";
            saveState();
            rebuildDeviceSpinner();
            updateControlEnabled(ble.isConnected(), ble.isConnecting());
            txtStatus.setText("Cleared saved device.");
        });

        row.addView(btnScan);
        row.addView(btnConnect);
        row.addView(btnForget);
        card.addView(row);

        chkAutoConnect = new CheckBox(this);
        chkAutoConnect.setText("Auto-connect on launch");
        chkAutoConnect.setTextColor(colText);
        chkAutoConnect.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        chkAutoConnect.setChecked(autoConnect);
        LinearLayout.LayoutParams acLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        acLp.topMargin = dp(8);
        chkAutoConnect.setLayoutParams(acLp);
        chkAutoConnect.setOnCheckedChangeListener((buttonView, isChecked) -> {
            autoConnect = isChecked;
            if (autoConnect && lastMac.isEmpty()) {
                int idx = spnDevices.getSelectedItemPosition();
                if (idx >= 0 && idx < deviceList.size()) {
                    BjBleClient.DeviceEntry d = deviceList.get(idx);
                    lastMac = d.address;
                    lastName = d.name;
                }
            }
            saveState();
            updateControlEnabled(ble.isConnected(), ble.isConnecting());
        });
        card.addView(chkAutoConnect);

        chkShowAll = new CheckBox(this);
        chkShowAll.setText("Show all BLE devices (not just BJ_LED*)");
        chkShowAll.setTextColor(colSubtext);
        chkShowAll.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        chkShowAll.setChecked(showAllBle);
        chkShowAll.setOnCheckedChangeListener((buttonView, isChecked) -> {
            showAllBle = isChecked;
            saveState();
            if (ble.isScanning()) {
                ble.startScan(showAllBle);
            }
        });
        card.addView(chkShowAll);

        return card;
    }

    private LinearLayout buildPowerColorCard() {
        LinearLayout card = makeCard("Power & Color");

        LinearLayout pRow = new LinearLayout(this);
        pRow.setOrientation(LinearLayout.HORIZONTAL);
        LinearLayout.LayoutParams prLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        prLp.bottomMargin = dp(10);
        pRow.setLayoutParams(prLp);

        btnPowerOn = makeButton("Turn On", COL_ON, 0xFFFFFFFF);
        LinearLayout.LayoutParams onLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        onLp.rightMargin = dp(8);
        btnPowerOn.setLayoutParams(onLp);
        btnPowerOn.setOnClickListener(v -> sendPower(true));

        btnPowerOff = makeButton("Turn Off", COL_OFF, 0xFFFFFFFF);
        LinearLayout.LayoutParams offLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        btnPowerOff.setLayoutParams(offLp);
        btnPowerOff.setOnClickListener(v -> sendPower(false));

        pRow.addView(btnPowerOn);
        pRow.addView(btnPowerOff);
        card.addView(pRow);

        viewPreview = new View(this);
        LinearLayout.LayoutParams pvLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, dp(32));
        pvLp.bottomMargin = dp(10);
        viewPreview.setLayoutParams(pvLp);
        card.addView(viewPreview);

        presetButtons.clear();
        for (int r = 0; r < 3; r++) {
            LinearLayout gRow = new LinearLayout(this);
            gRow.setOrientation(LinearLayout.HORIZONTAL);
            LinearLayout.LayoutParams grLp = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
            grLp.bottomMargin = dp(6);
            gRow.setLayoutParams(grLp);
            for (int c = 0; c < 3; c++) {
                final Preset p = PRESETS[r * 3 + c];
                int fill = Color.rgb(p.r, p.g, p.b);
                int luma = (p.r * 299 + p.g * 587 + p.b * 114) / 1000;
                Button pb = makeButton(p.label, fill, luma > 140 ? 0xFF0F172A : 0xFFFFFFFF);
                pb.setBackground(roundedBox(fill, colBorder, 8));
                pb.setMinHeight(dp(36));
                pb.setMinimumHeight(dp(36));
                pb.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
                LinearLayout.LayoutParams pbLp = new LinearLayout.LayoutParams(
                        0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
                if (c < 2) pbLp.rightMargin = dp(6);
                pb.setLayoutParams(pbLp);
                pb.setOnClickListener(v -> {
                    curR = p.r;
                    curG = p.g;
                    curB = p.b;
                    curW = p.w;
                    syncColorUi();
                    sendCurrentRgbw(false);
                });
                presetButtons.add(pb);
                gRow.addView(pb);
            }
            card.addView(gRow);
        }

        seekR = addSliderRow(card, "Red", 255, v -> { curR = v; }, false, lblOut -> lblR = lblOut);
        seekG = addSliderRow(card, "Green", 255, v -> { curG = v; }, false, lblOut -> lblG = lblOut);
        seekB = addSliderRow(card, "Blue", 255, v -> { curB = v; }, false, lblOut -> lblB = lblOut);
        seekW = addSliderRow(card, "White", 255, v -> { curW = v; }, false, lblOut -> lblW = lblOut);
        seekBright = addSliderRow(card, "Brightness", 100, v -> { curBright = v; }, true, lblOut -> lblBright = lblOut);

        return card;
    }

    private interface IntConsumer { void accept(int v); }
    private interface TextViewConsumer { void accept(TextView tv); }

    private SeekBar addSliderRow(LinearLayout parent, String title, int maxVal,
                                 IntConsumer onVal, boolean isPercent, TextViewConsumer lblSink) {
        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams rLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        rLp.topMargin = dp(4);
        row.setLayoutParams(rLp);

        TextView name = new TextView(this);
        name.setText(title);
        name.setTextColor(colSubtext);
        name.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        name.setLayoutParams(new LinearLayout.LayoutParams(dp(74), ViewGroup.LayoutParams.WRAP_CONTENT));

        SeekBar sb = new SeekBar(this);
        sb.setMax(maxVal);
        sb.setLayoutParams(new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView val = new TextView(this);
        val.setTextColor(colText);
        val.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        val.setGravity(Gravity.END);
        val.setLayoutParams(new LinearLayout.LayoutParams(dp(44), ViewGroup.LayoutParams.WRAP_CONTENT));
        lblSink.accept(val);

        sb.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar seekBar, int progress, boolean fromUser) {
                if (suppressUi || !fromUser) return;
                onVal.accept(progress);
                val.setText(isPercent ? (progress + "%") : String.valueOf(progress));
                updatePreviewBox();
                sendCurrentRgbw(true);
            }

            @Override
            public void onStartTrackingTouch(SeekBar seekBar) {}

            @Override
            public void onStopTrackingTouch(SeekBar seekBar) {
                if (suppressUi) return;
                sendCurrentRgbw(false);
                saveState();
            }
        });

        row.addView(name);
        row.addView(sb);
        row.addView(val);
        parent.addView(row);
        return sb;
    }

    private LinearLayout buildEffectsCard() {
        LinearLayout card = makeCard("Built-in Effects");

        spnMode = new Spinner(this);
        spnMode.setBackground(roundedBox(colMutedBtn, colBorder, 8));
        spnMode.setPadding(dp(8), dp(8), dp(8), dp(8));
        spnMode.setAdapter(makeThemedAdapter(BjProtocol.MODE_NAMES));
        spnMode.setSelection(Math.max(0, Math.min(BjProtocol.MODE_NAMES.length - 1, curMode)));
        LinearLayout.LayoutParams mLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        mLp.bottomMargin = dp(8);
        spnMode.setLayoutParams(mLp);
        spnMode.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(AdapterView<?> parent, View view, int pos, long id) {
                if (suppressUi) return;
                curMode = pos;
                if (ble.isConnected()) {
                    sendCurrentMode();
                }
            }
            @Override
            public void onNothingSelected(AdapterView<?> parent) {}
        });
        card.addView(spnMode);

        LinearLayout sRow = new LinearLayout(this);
        sRow.setOrientation(LinearLayout.HORIZONTAL);
        sRow.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams srLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        srLp.bottomMargin = dp(10);
        sRow.setLayoutParams(srLp);

        TextView sName = new TextView(this);
        sName.setText("Speed");
        sName.setTextColor(colSubtext);
        sName.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        sName.setLayoutParams(new LinearLayout.LayoutParams(dp(56), ViewGroup.LayoutParams.WRAP_CONTENT));

        seekSpeed = new SeekBar(this);
        seekSpeed.setMax(9);
        seekSpeed.setProgress(Math.max(0, Math.min(9, curSpeed - 1)));
        seekSpeed.setLayoutParams(new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        lblSpeed = new TextView(this);
        lblSpeed.setText(curSpeed + " / 10");
        lblSpeed.setTextColor(colText);
        lblSpeed.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        lblSpeed.setGravity(Gravity.END);
        lblSpeed.setLayoutParams(new LinearLayout.LayoutParams(dp(52), ViewGroup.LayoutParams.WRAP_CONTENT));

        seekSpeed.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar sb, int p, boolean fromUser) {
                curSpeed = p + 1;
                lblSpeed.setText(curSpeed + " / 10");
            }
            @Override
            public void onStartTrackingTouch(SeekBar sb) {}
            @Override
            public void onStopTrackingTouch(SeekBar sb) {
                saveState();
                sendCurrentMode();
            }
        });

        sRow.addView(sName);
        sRow.addView(seekSpeed);
        sRow.addView(lblSpeed);
        card.addView(sRow);

        LinearLayout actRow = new LinearLayout(this);
        actRow.setOrientation(LinearLayout.HORIZONTAL);
        btnApplyMode = makeButton("Apply Effect", colAccent, colAccentText);
        LinearLayout.LayoutParams amLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        amLp.rightMargin = dp(8);
        btnApplyMode.setLayoutParams(amLp);
        btnApplyMode.setOnClickListener(v -> {
            sendCurrentMode();
            txtStatus.setText("Effect applied.");
        });

        btnStopMode = makeButton("Stop Effect", colMutedBtn, colText);
        LinearLayout.LayoutParams smLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        btnStopMode.setLayoutParams(smLp);
        btnStopMode.setOnClickListener(v -> {
            sendCurrentRgbw(false);
            txtStatus.setText("Effect stopped (restored solid color).");
        });

        actRow.addView(btnApplyMode);
        actRow.addView(btnStopMode);
        card.addView(actRow);

        return card;
    }

    private LinearLayout buildTimersCard() {
        LinearLayout card = makeCard("Timers / Schedules (Stored on Strip)");

        LinearLayout topRow = new LinearLayout(this);
        topRow.setOrientation(LinearLayout.HORIZONTAL);
        topRow.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams trLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        trLp.bottomMargin = dp(8);
        topRow.setLayoutParams(trLp);

        spnTimerSlot = new Spinner(this);
        spnTimerSlot.setBackground(roundedBox(colMutedBtn, colBorder, 8));
        spnTimerSlot.setPadding(dp(8), dp(6), dp(8), dp(6));
        spnTimerSlot.setAdapter(makeThemedAdapter(new String[] { "Timer 1", "Timer 2", "Timer 3", "Timer 4" }));
        LinearLayout.LayoutParams slLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        slLp.rightMargin = dp(10);
        spnTimerSlot.setLayoutParams(slLp);
        spnTimerSlot.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(AdapterView<?> parent, View view, int pos, long id) {
                if (suppressUi) return;
                loadTimerSlotToUi(pos);
            }
            @Override
            public void onNothingSelected(AdapterView<?> parent) {}
        });

        swTimerEn = new Switch(this);
        swTimerEn.setText("Enabled ");
        swTimerEn.setTextColor(colText);
        swTimerEn.setOnCheckedChangeListener((btn, isChecked) -> {
            if (suppressUi) return;
            timers[selectedTimer].enabled = isChecked;
        });

        topRow.addView(spnTimerSlot);
        topRow.addView(swTimerEn);
        card.addView(topRow);

        LinearLayout midRow = new LinearLayout(this);
        midRow.setOrientation(LinearLayout.HORIZONTAL);
        midRow.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams mrLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        mrLp.bottomMargin = dp(8);
        midRow.setLayoutParams(mrLp);

        spnTimerAction = new Spinner(this);
        spnTimerAction.setBackground(roundedBox(colMutedBtn, colBorder, 8));
        spnTimerAction.setPadding(dp(8), dp(6), dp(8), dp(6));
        spnTimerAction.setAdapter(makeThemedAdapter(new String[] { "Turn On", "Turn Off" }));
        LinearLayout.LayoutParams aLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        aLp.rightMargin = dp(10);
        spnTimerAction.setLayoutParams(aLp);
        spnTimerAction.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(AdapterView<?> parent, View view, int pos, long id) {
                if (suppressUi) return;
                timers[selectedTimer].turnOn = (pos == 0);
            }
            @Override
            public void onNothingSelected(AdapterView<?> parent) {}
        });

        btnTimerTime = makeButton("08:00", colMutedBtn, colText);
        LinearLayout.LayoutParams tmLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        btnTimerTime.setLayoutParams(tmLp);
        btnTimerTime.setOnClickListener(v -> {
            TimerSlot t = timers[selectedTimer];
            TimePickerDialog dlg = new TimePickerDialog(this, (view, hourOfDay, minute) -> {
                t.hour = hourOfDay;
                t.minute = minute;
                btnTimerTime.setText(String.format(Locale.US, "%02d:%02d", t.hour, t.minute));
            }, t.hour, t.minute, true);
            dlg.show();
        });

        midRow.addView(spnTimerAction);
        midRow.addView(btnTimerTime);
        card.addView(midRow);

        LinearLayout dayRow = new LinearLayout(this);
        dayRow.setOrientation(LinearLayout.HORIZONTAL);
        LinearLayout.LayoutParams drLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        drLp.bottomMargin = dp(10);
        dayRow.setLayoutParams(drLp);
        for (int d = 0; d < 7; d++) {
            final int dayIdx = d;
            Button db = makeButton(DAY_LABELS[d], colMutedBtn, colText);
            db.setMinHeight(dp(36));
            db.setMinimumHeight(dp(36));
            db.setPadding(0, 0, 0, 0);
            LinearLayout.LayoutParams dbLp = new LinearLayout.LayoutParams(
                    0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
            if (d < 6) dbLp.rightMargin = dp(4);
            db.setLayoutParams(dbLp);
            db.setOnClickListener(v -> {
                timers[selectedTimer].daysMask ^= (1 << dayIdx);
                refreshDayButtons();
            });
            dayButtons[d] = db;
            dayRow.addView(db);
        }
        card.addView(dayRow);

        LinearLayout btnRow = new LinearLayout(this);
        btnRow.setOrientation(LinearLayout.HORIZONTAL);
        btnSyncClock = makeButton("Sync Clock", colMutedBtn, colText);
        LinearLayout.LayoutParams scLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        scLp.rightMargin = dp(8);
        btnSyncClock.setLayoutParams(scLp);
        btnSyncClock.setOnClickListener(v -> {
            ble.send(BjProtocol.syncCurrentLocalTime(), false);
            Toast.makeText(this, "Clock synced to LED strip", Toast.LENGTH_SHORT).show();
        });

        btnSaveTimer = makeButton("Save Timer", colAccent, colAccentText);
        LinearLayout.LayoutParams svLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1.3f);
        btnSaveTimer.setLayoutParams(svLp);
        btnSaveTimer.setOnClickListener(v -> {
            TimerSlot t = timers[selectedTimer];
            saveState();
            ble.send(BjProtocol.syncCurrentLocalTime(), false);
            ble.send(BjProtocol.timer(selectedTimer, t.enabled, t.turnOn, t.hour, t.minute, t.daysMask), false);
            Toast.makeText(this, "Timer " + (selectedTimer + 1) + " sent to strip", Toast.LENGTH_SHORT).show();
        });

        btnRow.addView(btnSyncClock);
        btnRow.addView(btnSaveTimer);
        card.addView(btnRow);

        return card;
    }

    /* ---------------------------------------------------------------------
     * UI Sync & Commands
     * --------------------------------------------------------------------- */
    private void rebuildDeviceSpinner() {
        List<BjBleClient.DeviceEntry> display = new ArrayList<>(deviceList);
        if (!lastMac.isEmpty()) {
            boolean found = false;
            for (BjBleClient.DeviceEntry d : display) {
                if (d.address.equalsIgnoreCase(lastMac)) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                display.add(new BjBleClient.DeviceEntry(
                        lastMac, lastName.isEmpty() ? "Saved BJ_LED" : lastName, 0));
            }
        }
        deviceList.clear();
        deviceList.addAll(display);

        List<String> labels = new ArrayList<>();
        int selIdx = 0;
        for (int i = 0; i < deviceList.size(); i++) {
            BjBleClient.DeviceEntry d = deviceList.get(i);
            if (d.rssi != 0) {
                labels.add(d.name + " [" + d.address + "] (" + d.rssi + " dBm)");
            } else {
                labels.add(d.name + " [" + d.address + "] (saved)");
            }
            if (!lastMac.isEmpty() && d.address.equalsIgnoreCase(lastMac)) {
                selIdx = i;
            }
        }
        if (labels.isEmpty()) {
            labels.add("No BJ_LED strips found yet");
        }
        spnDevices.setAdapter(makeThemedAdapter(labels));
        if (!deviceList.isEmpty()) {
            spnDevices.setSelection(selIdx);
        }
    }

    private void updatePreviewBox() {
        int r = BjProtocol.scaleChannel(curR, curBright);
        int g = BjProtocol.scaleChannel(curG, curBright);
        int b = BjProtocol.scaleChannel(curB, curBright);
        int w = BjProtocol.scaleChannel(curW, curBright);
        int pr = Math.min(255, r + w);
        int pg = Math.min(255, g + w);
        int pb = Math.min(255, b + w);
        viewPreview.setBackground(roundedBox(Color.rgb(pr, pg, pb), colBorder, 8));
    }

    private void syncColorUi() {
        suppressUi = true;
        seekR.setProgress(curR);
        seekG.setProgress(curG);
        seekB.setProgress(curB);
        seekW.setProgress(curW);
        seekBright.setProgress(curBright);
        lblR.setText(String.valueOf(curR));
        lblG.setText(String.valueOf(curG));
        lblB.setText(String.valueOf(curB));
        lblW.setText(String.valueOf(curW));
        lblBright.setText(curBright + "%");
        updatePreviewBox();
        suppressUi = false;
    }

    private void loadTimerSlotToUi(int slot) {
        selectedTimer = Math.max(0, Math.min(BjProtocol.TIMER_COUNT - 1, slot));
        TimerSlot t = timers[selectedTimer];
        suppressUi = true;
        spnTimerSlot.setSelection(selectedTimer);
        swTimerEn.setChecked(t.enabled);
        spnTimerAction.setSelection(t.turnOn ? 0 : 1);
        btnTimerTime.setText(String.format(Locale.US, "%02d:%02d", t.hour, t.minute));
        refreshDayButtons();
        suppressUi = false;
    }

    private void refreshDayButtons() {
        int mask = timers[selectedTimer].daysMask;
        for (int d = 0; d < 7; d++) {
            boolean active = (mask & (1 << d)) != 0;
            dayButtons[d].setBackground(roundedBox(active ? colAccent : colMutedBtn, 0, 6));
            dayButtons[d].setTextColor(active ? colAccentText : colText);
        }
    }

    private void updateControlEnabled(boolean connected, boolean connecting) {
        btnConnect.setText(connected ? "Disconnect" : (connecting ? "Connecting..." : "Connect"));
        btnConnect.setEnabled(!connecting);
        btnForget.setEnabled(!lastMac.isEmpty());
        btnForget.setAlpha(lastMac.isEmpty() ? 0.45f : 1.0f);

        float alpha = connected ? 1.0f : 0.45f;
        View[] controls = new View[] {
                btnPowerOn, btnPowerOff, seekR, seekG, seekB, seekW, seekBright,
                spnMode, seekSpeed, btnApplyMode, btnStopMode, btnSyncClock, btnSaveTimer
        };
        for (View v : controls) {
            v.setEnabled(connected);
            v.setAlpha(alpha);
        }
        for (View pb : presetButtons) {
            pb.setEnabled(connected);
            pb.setAlpha(alpha);
        }
    }

    private void sendPower(boolean on) {
        if (on) {
            int r = BjProtocol.scaleChannel(curR, curBright);
            int g = BjProtocol.scaleChannel(curG, curBright);
            int b = BjProtocol.scaleChannel(curB, curBright);
            int w = BjProtocol.scaleChannel(curW, curBright);
            ble.send(BjProtocol.powerOn(r, g, b, w), false);
        } else {
            ble.send(BjProtocol.powerOff(), false);
        }
    }

    private void sendCurrentRgbw(boolean coalescable) {
        int r = BjProtocol.scaleChannel(curR, curBright);
        int g = BjProtocol.scaleChannel(curG, curBright);
        int b = BjProtocol.scaleChannel(curB, curBright);
        int w = BjProtocol.scaleChannel(curW, curBright);
        ble.send(BjProtocol.rgbw(r, g, b, w), coalescable);
    }

    private void sendCurrentMode() {
        ble.send(BjProtocol.mode(curMode, curSpeed), false);
    }
}
