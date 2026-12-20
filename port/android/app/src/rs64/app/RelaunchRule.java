package rs64.app;

public final class RelaunchRule {
    public static final long NEVER = -1;
    public static final long MIN_GAP_MS = 10000;

    private RelaunchRule() {
    }

    public static boolean allowed(long lastMs, long nowMs) {
        if (lastMs == NEVER || nowMs < lastMs) {
            return true;
        }
        return nowMs - lastMs >= MIN_GAP_MS;
    }
}
