package rs64.app;

public class RelaunchRuleTest {
    static int failures;

    static void expect(boolean ok, String what) {
        if (!ok) {
            failures++;
            System.out.println("FAIL: " + what);
        }
    }

    public static void main(String[] args) {
        expect(RelaunchRule.allowed(RelaunchRule.NEVER, 5000), "first relaunch allowed");
        expect(!RelaunchRule.allowed(100000, 100000), "relaunch at the same moment refused");
        expect(!RelaunchRule.allowed(100000, 109999), "relaunch 9.999 s later refused");
        expect(RelaunchRule.allowed(100000, 110000), "relaunch 10 s later allowed");
        expect(RelaunchRule.allowed(100000, 500000), "relaunch long after allowed");
        expect(RelaunchRule.allowed(900000, 3000), "relaunch after a reboot allowed");
        if (failures > 0) {
            System.out.println(failures + " checks failed");
            System.exit(1);
        }
        System.out.println("RelaunchRuleTest: all passed");
    }
}
