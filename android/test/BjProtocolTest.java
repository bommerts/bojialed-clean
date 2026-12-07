import com.local.bojialedclean.BjProtocol;
import java.util.Arrays;

public final class BjProtocolTest {
    private static int failures = 0;

    private static void check(String name, byte[] actual, int... expected) {
        byte[] exp = new byte[expected.length];
        for (int i = 0; i < expected.length; i++) {
            exp[i] = (byte) (expected[i] & 0xFF);
        }
        if (!Arrays.equals(actual, exp)) {
            System.out.println("FAIL [" + name + "]");
            failures++;
        } else {
            System.out.println("PASS [" + name + "]");
        }
    }

    public static void main(String[] args) {
        check("power_off", BjProtocol.powerOff(), 0x69, 0x96, 0x02, 0x01, 0x00);
        check("power_on", BjProtocol.powerOn(0xFF, 0x80, 0x00, 0x40),
                0x69, 0x96, 0x06, 0x01, 0x01, 0xFF, 0x80, 0x00, 0x40);
        check("rgbw", BjProtocol.rgbw(0x7F, 0x00, 0x00, 0x7F),
                0x69, 0x96, 0x05, 0x02, 0x7F, 0x00, 0x00, 0x7F);
        check("mode_fast", BjProtocol.mode(0x0E, 10),
                0x69, 0x96, 0x03, 0x03, 0x0E, 0x01);
        check("mode_slow", BjProtocol.mode(0x03, 1),
                0x69, 0x96, 0x03, 0x03, 0x03, 0x0A);
        check("sync_time", BjProtocol.syncTime(0x6753A210L, 7),
                0x69, 0x96, 0x06, 0x07, 0x67, 0x53, 0xA2, 0x10, 0x07);
        check("timer_on", BjProtocol.timer(1, true, true, 7, 30, 0x15),
                0x69, 0x96, 0x06, 0x05, 0x01, 0x95, 0x07, 0x1E, 0x01);

        if (!BjProtocol.isBojiaLedName("BJ_LED_MHC") || BjProtocol.isBojiaLedName("Other")) {
            System.out.println("FAIL [device_name]");
            failures++;
        } else {
            System.out.println("PASS [device_name]");
        }
        if (BjProtocol.scaleChannel(200, 50) != 100) {
            System.out.println("FAIL [scale]");
            failures++;
        } else {
            System.out.println("PASS [scale]");
        }

        if (failures > 0) {
            System.exit(1);
        }
        System.out.println("All Android protocol tests passed.");
    }
}
