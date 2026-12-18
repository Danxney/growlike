package com.example.growlike;

import android.content.Context;
import android.graphics.Canvas;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;

import java.util.concurrent.atomic.AtomicBoolean;

/**
 * Thin Android shell around the C++ engine (libgrowlike.so).
 * Forwards all touches to C++, lets C++ draw the entire UI into an int[]
 * framebuffer (0xAARRGGBB), then blits it full-screen to the canvas.
 */
public class GameView extends SurfaceView implements SurfaceHolder.Callback, Runnable {

    static {
        System.loadLibrary("growlike");
    }

    private final Thread renderThread;
    private final AtomicBoolean running = new AtomicBoolean(false);
    private final Object surfaceLock = new Object();
    private int surfaceW = 0, surfaceH = 0;
    private long lastFrameNs = 0;

    public GameView(Context context) {
        super(context);
        getHolder().addCallback(this);
        setFocusable(true);
        renderThread = new Thread(this, "GrowLikeRender");
    }

    // JNI
    private native void nativeSetRenderSize(int w, int h);
    private native void nativeUpdate(float dt);
    private native void nativeRender(int[] pixels, int width, int height);
    private native void nativeTap(float x, float y);
    private native void nativeOnPause();
    private native void nativeOnResume();

    @Override public void surfaceCreated(SurfaceHolder holder) {
        running.set(true);
        renderThread.start();
    }

    @Override public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        synchronized (surfaceLock) {
            surfaceW = width;
            surfaceH = height;
        }
        nativeSetRenderSize(width, height);
    }

    @Override public void surfaceDestroyed(SurfaceHolder holder) {
        running.set(false);
        try { renderThread.join(); } catch (InterruptedException ignored) {}
    }

    @Override public void run() {
        int[] frame = null;
        while (running.get()) {
            Canvas canvas = null;
            try {
                canvas = getHolder().lockCanvas();
                if (canvas == null) continue;

                synchronized (surfaceLock) {
                    if (surfaceW <= 0 || surfaceH <= 0) continue;
                    if (frame == null || frame.length != surfaceW * surfaceH) {
                        frame = new int[surfaceW * surfaceH];
                    }
                    long now = System.nanoTime();
                    float dt = (lastFrameNs == 0) ? 0.016f : (now - lastFrameNs) * 1e-9f;
                    lastFrameNs = now;
                    if (dt > 0.1f) dt = 0.016f; // clamp spikes

                    nativeUpdate(dt);
                    nativeRender(frame, surfaceW, surfaceH);
                }

                canvas.drawBitmap(frame, 0, surfaceW, 0, 0, surfaceW, surfaceH, false, null);
            } finally {
                if (canvas != null) getHolder().unlockCanvasAndPost(canvas);
            }
        }
    }

    @Override public boolean onTouchEvent(MotionEvent event) {
        int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_UP) {
            float x = event.getX();
            float y = event.getY();
            // Only forward taps (DOWN->UP at roughly same spot is handled in C++ via state)
            nativeTap(x, y);
        }
        return true;
    }

    public void onPause() {
        nativeOnPause();
    }

    public void onResume() {
        nativeOnResume();
        lastFrameNs = 0;
    }
}
