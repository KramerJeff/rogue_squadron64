package rs64.app;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;

public class RelaunchActivity extends Activity {
    static final String EXTRA_PID = "rs64.app.pid";

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        int pid = getIntent().getIntExtra(EXTRA_PID, -1);
        if (pid > 0 && pid != android.os.Process.myPid()) {
            android.os.Process.killProcess(pid);
        }
        Intent game = new Intent(this, GameActivity.class);
        game.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK);
        startActivity(game);
        finish();
        Runtime.getRuntime().exit(0);
    }
}
