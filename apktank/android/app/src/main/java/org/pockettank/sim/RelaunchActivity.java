package org.pockettank.sim;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.os.SystemClock;

import java.io.File;

/* pocket-ant-farm: THE FARM'S SHAPE picked - the app started again in the other shape's libraries
 * (PocketTankActivity.farmHop). It runs in a process of its own (":relaunch", AndroidManifest.xml): it ends the
 * farm's process, whose native libraries cannot be swapped while it lives, waits for it to go, starts the farm
 * afresh and ends itself. */
public class RelaunchActivity extends Activity {
    static final String EXTRA_PID = "org.pockettank.sim.FARM_PID";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        int pid = getIntent().getIntExtra(EXTRA_PID, -1);
        if (pid > 0 && pid != android.os.Process.myPid()) {
            android.os.Process.killProcess(pid);
            for (int k = 0; k < 100 && new File("/proc/" + pid).exists(); k++) SystemClock.sleep(20);   /* (2 s at most) */
        }
        Intent i = new Intent(this, PocketTankActivity.class);
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK);
        startActivity(i);
        finish();
        Runtime.getRuntime().exit(0);
    }
}
