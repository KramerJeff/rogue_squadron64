package rs64.probe;

import android.app.Presentation;
import android.content.Context;
import android.os.Bundle;
import android.view.Display;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.widget.FrameLayout;
import android.widget.TextView;

public class BottomPresentation extends Presentation {
    public interface Listener {
        void bottomSurface(SurfaceHolder holder);
        void bottomTouched();
    }

    private final Listener listener;
    private TextView text;

    public BottomPresentation(Context outer, Display display, Listener listener) {
        super(outer, display);
        this.listener = listener;
    }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        FrameLayout root = new FrameLayout(getContext());
        SurfaceView surface = new SurfaceView(getContext());
        text = new TextView(getContext());
        text.setTextColor(0xFF000000);
        text.setTextSize(18);
        text.setText("bottom screen");
        root.addView(surface);
        root.addView(text);
        setContentView(root);
        surface.getHolder().addCallback(new SurfaceHolder.Callback() {
            @Override
            public void surfaceCreated(SurfaceHolder holder) {
                listener.bottomSurface(holder);
            }

            @Override
            public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
            }

            @Override
            public void surfaceDestroyed(SurfaceHolder holder) {
            }
        });
        surface.setOnTouchListener((v, e) -> {
            if (e.getActionMasked() == MotionEvent.ACTION_DOWN) {
                listener.bottomTouched();
            }
            return true;
        });
    }

    public void show(String s) {
        if (text != null) {
            text.setText(s);
        }
    }
}
