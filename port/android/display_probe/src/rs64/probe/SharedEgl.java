package rs64.probe;

import android.opengl.EGL14;
import android.opengl.EGLConfig;
import android.opengl.EGLContext;
import android.opengl.EGLDisplay;
import android.opengl.EGLExt;
import android.opengl.EGLSurface;
import android.opengl.GLES30;
import android.view.Surface;

public class SharedEgl {
    private EGLDisplay display = EGL14.EGL_NO_DISPLAY;
    private EGLConfig config;
    private EGLContext context = EGL14.EGL_NO_CONTEXT;
    private String error = "";

    public boolean init() {
        display = EGL14.eglGetDisplay(EGL14.EGL_DEFAULT_DISPLAY);
        int[] version = new int[2];
        if (display == EGL14.EGL_NO_DISPLAY || !EGL14.eglInitialize(display, version, 0, version, 1)) {
            error = "eglInitialize 0x" + Integer.toHexString(EGL14.eglGetError());
            return false;
        }
        int[] attribs = {
            EGL14.EGL_RED_SIZE, 8, EGL14.EGL_GREEN_SIZE, 8, EGL14.EGL_BLUE_SIZE, 8,
            EGL14.EGL_RENDERABLE_TYPE, EGLExt.EGL_OPENGL_ES3_BIT_KHR,
            EGL14.EGL_SURFACE_TYPE, EGL14.EGL_WINDOW_BIT, EGL14.EGL_NONE
        };
        EGLConfig[] configs = new EGLConfig[1];
        int[] count = new int[1];
        if (!EGL14.eglChooseConfig(display, attribs, 0, configs, 0, 1, count, 0) || count[0] == 0) {
            error = "eglChooseConfig 0x" + Integer.toHexString(EGL14.eglGetError());
            return false;
        }
        config = configs[0];
        int[] ctx = {EGL14.EGL_CONTEXT_CLIENT_VERSION, 3, EGL14.EGL_NONE};
        context = EGL14.eglCreateContext(display, config, EGL14.EGL_NO_CONTEXT, ctx, 0);
        if (context == EGL14.EGL_NO_CONTEXT) {
            error = "eglCreateContext 0x" + Integer.toHexString(EGL14.eglGetError());
            return false;
        }
        return true;
    }

    public EGLSurface surface(Surface s) {
        int[] none = {EGL14.EGL_NONE};
        EGLSurface surface = EGL14.eglCreateWindowSurface(display, config, s, none, 0);
        if (surface == EGL14.EGL_NO_SURFACE) {
            error = "eglCreateWindowSurface 0x" + Integer.toHexString(EGL14.eglGetError());
        }
        return surface;
    }

    public boolean draw(EGLSurface surface, float r, float g, float b) {
        if (!EGL14.eglMakeCurrent(display, surface, surface, context)) {
            error = "eglMakeCurrent 0x" + Integer.toHexString(EGL14.eglGetError());
            return false;
        }
        GLES30.glClearColor(r, g, b, 1.0f);
        GLES30.glClear(GLES30.GL_COLOR_BUFFER_BIT);
        int gl = GLES30.glGetError();
        if (gl != GLES30.GL_NO_ERROR) {
            error = "glClear 0x" + Integer.toHexString(gl);
            return false;
        }
        if (!EGL14.eglSwapBuffers(display, surface)) {
            error = "eglSwapBuffers 0x" + Integer.toHexString(EGL14.eglGetError());
            return false;
        }
        return true;
    }

    public void swapInterval(int n) {
        EGL14.eglSwapInterval(display, n);
    }

    public String error() {
        return error;
    }
}
