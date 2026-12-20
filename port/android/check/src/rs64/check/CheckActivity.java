package rs64.check;

import android.content.Context;
import android.hardware.display.DisplayManager;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.Display;
import android.view.SurfaceHolder;

import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

public class CheckActivity extends SDLActivity implements DisplayManager.DisplayListener {
    static void check(String s) {
        Log.i("CHECK", "CHECK: " + s);
    }

    private DisplayManager displays;

    static String stateName(int state) {
        switch (state) {
            case Display.STATE_OFF: return "OFF";
            case Display.STATE_ON: return "ON";
            case Display.STATE_DOZE: return "DOZE";
            case Display.STATE_DOZE_SUSPEND: return "DOZE_SUSPEND";
            case Display.STATE_VR: return "VR";
            case Display.STATE_ON_SUSPEND: return "ON_SUSPEND";
            default: return "UNKNOWN(" + state + ")";
        }
    }

    private void logDisplay(int id) {
        Display d = displays.getDisplay(id);
        if (d == null) {
            check("display " + id + " state gone");
        } else {
            check("display " + id + " state " + stateName(d.getState()));
        }
    }

    @Override
    protected void onCreate(Bundle state) {
        check("onCreate");
        super.onCreate(state);
        displays = getSystemService(DisplayManager.class);
        for (Display d : displays.getDisplays()) {
            logDisplay(d.getDisplayId());
        }
        displays.registerDisplayListener(this, new Handler(Looper.getMainLooper()));
    }

    @Override
    protected SDLSurface createSDLSurface(Context context) {
        return new CheckSurface(context);
    }

    @Override
    protected void onStart() {
        check("onStart");
        super.onStart();
    }

    @Override
    protected void onResume() {
        check("onResume");
        super.onResume();
    }

    @Override
    protected void onPause() {
        check("onPause");
        super.onPause();
    }

    @Override
    protected void onStop() {
        check("onStop");
        super.onStop();
    }

    @Override
    protected void onDestroy() {
        check("onDestroy");
        if (displays != null) {
            displays.unregisterDisplayListener(this);
        }
        super.onDestroy();
    }

    @Override
    public void onDisplayAdded(int id) {
        check("display " + id + " added");
        logDisplay(id);
    }

    @Override
    public void onDisplayRemoved(int id) {
        check("display " + id + " removed");
    }

    @Override
    public void onDisplayChanged(int id) {
        logDisplay(id);
    }

    static class CheckSurface extends SDLSurface {
        CheckSurface(Context context) {
            super(context);
        }

        @Override
        public void surfaceCreated(SurfaceHolder holder) {
            check("surfaceCreated");
            super.surfaceCreated(holder);
        }

        @Override
        public void surfaceDestroyed(SurfaceHolder holder) {
            check("surfaceDestroyed");
            super.surfaceDestroyed(holder);
        }
    }
}
