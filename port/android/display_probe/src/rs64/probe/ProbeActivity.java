package rs64.probe;

import android.app.Activity;
import android.hardware.display.DisplayManager;
import android.opengl.EGL14;
import android.opengl.EGLSurface;
import android.os.Bundle;
import android.os.SystemClock;
import android.util.Log;
import android.view.Display;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.widget.FrameLayout;
import android.widget.TextView;

import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

public class ProbeActivity extends Activity implements BottomPresentation.Listener {
    private static final String TAG = "ProbeActivity";
    private static final long MEASURE_MS = 10000;

    private final StringBuilder lines = new StringBuilder();
    private final CountDownLatch topReady = new CountDownLatch(1);
    private final CountDownLatch bottomReady = new CountDownLatch(1);
    private TextView text;
    private BottomPresentation bottom;
    private volatile SurfaceHolder topHolder;
    private volatile SurfaceHolder bottomHolder;
    private volatile boolean touched;
    private volatile boolean running = true;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        FrameLayout root = new FrameLayout(this);
        SurfaceView surface = new SurfaceView(this);
        text = new TextView(this);
        text.setTextColor(0xFFFFFFFF);
        text.setTextSize(16);
        root.addView(surface);
        root.addView(text);
        setContentView(root);
        surface.getHolder().addCallback(new SurfaceHolder.Callback() {
            @Override
            public void surfaceCreated(SurfaceHolder holder) {
                topHolder = holder;
                topReady.countDown();
            }

            @Override
            public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
            }

            @Override
            public void surfaceDestroyed(SurfaceHolder holder) {
                running = false;
            }
        });

        DisplayManager dm = getSystemService(DisplayManager.class);
        Display[] presentation = dm.getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION);
        Display[] all = dm.getDisplays();
        report("displays", String.valueOf(presentation.length + 1) + " (all " + all.length + ")");
        report("display_default", describe(getDisplay()));
        for (Display d : all) {
            if (d.getDisplayId() != getDisplay().getDisplayId()) {
                report("display_other", describe(d));
            }
        }
        if (presentation.length == 0) {
            report("presentation_shown", "false no presentation display");
            bottomReady.countDown();
        } else {
            report("display_bottom", describe(presentation[0]));
            try {
                bottom = new BottomPresentation(this, presentation[0], this);
                bottom.show();
                report("presentation_shown", "true");
            } catch (RuntimeException e) {
                report("presentation_shown", "false " + e);
                bottom = null;
                bottomReady.countDown();
            }
        }
        new Thread(this::render, "probe-render").start();
    }

    @Override
    protected void onDestroy() {
        running = false;
        if (bottom != null) {
            bottom.dismiss();
        }
        super.onDestroy();
    }

    @Override
    public void bottomSurface(SurfaceHolder holder) {
        bottomHolder = holder;
        bottomReady.countDown();
    }

    @Override
    public void bottomTouched() {
        if (!touched) {
            touched = true;
            report("touch_bottom", "true");
        }
    }

    private static String describe(Display d) {
        android.graphics.Point size = new android.graphics.Point();
        d.getRealSize(size);
        return "id " + d.getDisplayId() + " name \"" + d.getName() + "\" " + size.x + "x" + size.y + " refreshRate "
            + d.getRefreshRate() + " rotation " + d.getRotation();
    }

    private void report(String key, String value) {
        String line = "PROBE: " + key + "=" + value;
        Log.i(TAG, line);
        synchronized (lines) {
            lines.append(line).append('\n');
        }
        String all = lines.toString();
        runOnUiThread(() -> {
            text.setText(all);
            if (bottom != null) {
                bottom.show(all);
            }
        });
    }

    private void render() {
        try {
            while (running && !topReady.await(5, TimeUnit.SECONDS)) {
                Log.i(TAG, "waiting for the top screen's surface; wake and unlock the device");
            }
            while (running && !bottomReady.await(5, TimeUnit.SECONDS)) {
                Log.i(TAG, "waiting for the bottom screen's surface");
            }
        } catch (InterruptedException e) {
            return;
        }
        SharedEgl egl = new SharedEgl();
        if (!egl.init() || topHolder == null) {
            report("shared_context", "false " + egl.error());
            return;
        }
        EGLSurface top = egl.surface(topHolder.getSurface());
        EGLSurface bot = bottomHolder != null ? egl.surface(bottomHolder.getSurface()) : EGL14.EGL_NO_SURFACE;
        if (bot == EGL14.EGL_NO_SURFACE) {
            report("shared_context", "false no bottom surface " + egl.error());
        } else if (egl.draw(top, 1, 0, 0) && egl.draw(bot, 0, 1, 0)) {
            report("shared_context", "true");
        } else {
            report("shared_context", "false " + egl.error());
        }
        egl.swapInterval(1);
        report("top_fps", String.format("%.1f", measure(egl, top)));
        if (bot != EGL14.EGL_NO_SURFACE) {
            report("bottom_fps", String.format("%.1f", measure(egl, bot)));
        } else {
            report("bottom_fps", "none");
        }
        if (!touched) {
            report("touch_bottom", "false so far: touch the bottom screen");
        }
        long frame = 0;
        while (running) {
            float t = (frame++ % 120) / 119.0f;
            egl.draw(top, 1 - t, 0, t);
            if (bot != EGL14.EGL_NO_SURFACE) {
                egl.draw(bot, t, 1, t);
            }
        }
    }

    private float measure(SharedEgl egl, EGLSurface surface) {
        long start = SystemClock.elapsedRealtime();
        long end = start + MEASURE_MS;
        int frames = 0;
        while (running && SystemClock.elapsedRealtime() < end) {
            float t = (frames % 60) / 59.0f;
            if (!egl.draw(surface, t, t, t)) {
                break;
            }
            frames++;
        }
        long ms = SystemClock.elapsedRealtime() - start;
        return ms > 0 ? frames * 1000.0f / ms : 0;
    }
}
