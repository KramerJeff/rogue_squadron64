package rs64.app;

import android.app.AlertDialog;
import android.content.Intent;
import android.content.SharedPreferences;
import android.net.Uri;
import android.os.Bundle;
import android.os.Looper;
import android.os.SystemClock;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.os.VibratorManager;
import android.util.Log;
import android.widget.Toast;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.util.concurrent.CountDownLatch;

import org.libsdl.app.SDLActivity;

public class GameActivity extends SDLActivity {
    static final String TAG = "rs64";
    static final int PICK_ROM = 1;
    static final long VIBRATE_MS = 10000;
    static final String MEMORY_MESSAGE = "Couldn't set up the game's memory; open the app again";

    private final RomStore store = new RomStore();
    private final CountDownLatch closed = new CountDownLatch(1);
    private volatile boolean romReady;
    private boolean resumed;

    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL2", "rs64"};
    }

    @Override
    protected String[] getArguments() {
        File files = getFilesDir();
        File save = new File(files, "save");
        save.mkdirs();
        return new String[] {"--rom", RomStore.romFile(files).getPath(), "--save-dir", save.getPath()};
    }

    @Override
    protected void onCreate(Bundle state) {
        romReady = store.check(getFilesDir()) == RomStore.State.READY;
        super.onCreate(state);
        if (SDLActivity.mBrokenLibraries) {
            return;
        }
        if (!romReady && state == null) {
            pickRom();
        }
    }

    @Override
    protected void resumeNativeThread() {
        if (romReady) {
            super.resumeNativeThread();
        }
    }

    @Override
    protected void onResume() {
        resumed = true;
        super.onResume();
    }

    @Override
    protected void onPause() {
        resumed = false;
        super.onPause();
    }

    @Override
    protected void onDestroy() {
        closed.countDown();
        super.onDestroy();
        if (isFinishing()) {
            Runtime.getRuntime().exit(0);
        }
    }

    private void pickRom() {
        Intent pick = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        pick.addCategory(Intent.CATEGORY_OPENABLE);
        pick.setType("*/*");
        startActivityForResult(pick, PICK_ROM);
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != PICK_ROM) {
            return;
        }
        if (result != RESULT_OK || data == null || data.getData() == null) {
            finish();
            return;
        }
        copyRom(data.getData());
    }

    private void copyRom(Uri uri) {
        Toast.makeText(this, "Copying the ROM", Toast.LENGTH_SHORT).show();
        new Thread(() -> {
            String problem;
            try (InputStream in = getContentResolver().openInputStream(uri)) {
                if (in == null) {
                    throw new IOException("the file could not be opened");
                }
                RomStore.Result r = store.install(in, getFilesDir());
                if (r.ok()) {
                    runOnUiThread(this::romInstalled);
                    return;
                }
                problem = "That isn't the Rogue Squadron (USA 1.0) ROM. Pick the .z64 file whose SHA-1 is "
                    + r.expectedSha1 + (r.actualSha1 != null ? ".\n\nThis file's SHA-1 is " + r.actualSha1 + "."
                    : ".\n\nThis file is larger than the ROM.");
            } catch (IOException | SecurityException e) {
                problem = "Couldn't copy that file: " + e.getMessage() + "\n\nPick the ROM again.";
            }
            String message = problem;
            runOnUiThread(() -> romFailed(message));
        }, "rs64 ROM copy").start();
    }

    private void romInstalled() {
        romReady = true;
        if (resumed) {
            super.resumeNativeThread();
        }
    }

    private void romFailed(String message) {
        if (isFinishing()) {
            return;
        }
        new AlertDialog.Builder(this)
            .setMessage(message)
            .setCancelable(false)
            .setPositiveButton("Pick again", (d, w) -> pickRom())
            .setNegativeButton("Close", (d, w) -> finish())
            .show();
    }

    private void showAndClose(String message) {
        runOnUiThread(() -> {
            if (isFinishing() || isDestroyed()) {
                closed.countDown();
                return;
            }
            new AlertDialog.Builder(this)
                .setMessage(message)
                .setCancelable(false)
                .setPositiveButton("Close", (d, w) -> {
                    closed.countDown();
                    finish();
                })
                .show();
        });
        if (Looper.myLooper() != Looper.getMainLooper()) {
            try {
                closed.await();
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
            }
        }
    }

    public void fatal(String message) {
        Log.e(TAG, message);
        showAndClose(message);
    }

    public void romRejected(String message) {
        Log.e(TAG, "ROM rejected: " + message);
        store.forget(getFilesDir());
        showAndClose(message + "\n\nThe app's copy of the ROM was deleted; open the app again to pick it.");
    }

    public void relaunch() {
        SharedPreferences prefs = getSharedPreferences("rs64", MODE_PRIVATE);
        long now = SystemClock.elapsedRealtime();
        long last = prefs.getLong("last_relaunch", RelaunchRule.NEVER);
        if (!RelaunchRule.allowed(last, now)) {
            fatal(MEMORY_MESSAGE);
            return;
        }
        prefs.edit().putLong("last_relaunch", now).commit();
        Log.i(TAG, "relaunching so the library loads at another address");
        Intent intent = new Intent(this, RelaunchActivity.class);
        intent.putExtra(RelaunchActivity.EXTRA_PID, android.os.Process.myPid());
        startActivity(intent);
        Runtime.getRuntime().exit(0);
    }

    public void vibrate(boolean on) {
        Vibrator v = getSystemService(VibratorManager.class).getDefaultVibrator();
        if (v == null || !v.hasVibrator()) {
            return;
        }
        if (on) {
            v.vibrate(VibrationEffect.createOneShot(VIBRATE_MS, VibrationEffect.DEFAULT_AMPLITUDE));
        } else {
            v.cancel();
        }
    }
}
