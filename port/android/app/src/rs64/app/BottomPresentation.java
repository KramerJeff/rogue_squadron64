package rs64.app;

import android.app.Presentation;
import android.content.Context;
import android.graphics.Color;
import android.os.Bundle;
import android.view.Display;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;

public class BottomPresentation extends Presentation {
    public interface Listener {
        void bottomSurface(Surface surface);
    }

    private final Listener listener;

    public BottomPresentation(Context outer, Display display, Listener listener) {
        super(outer, display);
        this.listener = listener;
    }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        SurfaceView view = new SurfaceView(getContext());
        getWindow().getDecorView().setBackgroundColor(Color.BLACK);
        setContentView(view);
        view.getHolder().addCallback(new SurfaceHolder.Callback() {
            @Override
            public void surfaceCreated(SurfaceHolder holder) {
                listener.bottomSurface(holder.getSurface());
            }

            @Override
            public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
                listener.bottomSurface(holder.getSurface());
            }

            @Override
            public void surfaceDestroyed(SurfaceHolder holder) {
                listener.bottomSurface(null);
            }
        });
    }
}
