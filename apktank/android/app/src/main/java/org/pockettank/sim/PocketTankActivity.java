package org.pockettank.sim;

import android.app.AlertDialog;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.os.Build;
import android.os.Bundle;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileInputStream;
import java.util.ArrayList;

/* The pocket-tank simulator (sim/) in SDL3's activity: libSDL3.so, then
 * libmain.so (apktank/platform/android_main.c + the sim). */
public class PocketTankActivity extends SDLActivity {
    /* pocket-cage: one library a screen shape (libmain_<height>.so, the cage 410 wide): the one whose
     * cage covers the most of this screen, stood up (a 16:10 tablet 656, a 16:9 screen 720, a 20:9
     * phone 880). The tank's build has the one libmain.so. */
    private static String sMain;

    /* pocket-ant-farm: THE FARM'S SHAPE (2026-12-19). A farm is TALL (the libraries above, upright) or WIDE
     * (libmain_w<width>.so, 720 tall, lying down): the shape is kept in farm_shape beside the save, written by the sim
     * (sim/main.c PT_SHAPE_SWITCH), and read here before a library is loaded. A pick on a new farm's WELCOME page calls
     * farmHop: the app restarts in the other shape's libraries and starts a new farm there (farm_new, once). */
    private static Boolean sWide;

    private static boolean hasWide() {
        String ws = BuildConfig.FARM_WIDTHS, hs = BuildConfig.CAGE_HEIGHTS;
        return ws != null && !ws.isEmpty() && hs != null && !hs.isEmpty();
    }

    private File farmFile(String name) {
        return new File(getFilesDir(), ".cache/pocket-bunny-cage/" + name);   /* (HOME is the files dir: android_main.c) */
    }

    private boolean farmWide() {
        if (sWide == null) {
            boolean w = false;
            if (hasWide()) {
                byte[] b = new byte[4];
                try (FileInputStream in = new FileInputStream(farmFile("farm_shape"))) {
                    w = in.read(b) == 4 && new String(b, "US-ASCII").equals("wide");
                } catch (Exception e) { /* none kept yet: tall */ }
            }
            sWide = w;
        }
        return sWide;
    }

    /* called by the sim's thread (android_main.c android_farm_hop) once the pick is kept and the farm saved: the
     * restart runs in a process of its own (RelaunchActivity), which ends this one first - its libraries stay loaded
     * in it for as long as it lives */
    public void farmHop(boolean newFarm) {
        if (newFarm) {
            try { farmFile("farm_new").createNewFile(); } catch (Exception e) { android.util.Log.w("pocket-bunny-cage", "farm_new: " + e); }
        }
        Intent i = new Intent(this, RelaunchActivity.class);
        i.putExtra(RelaunchActivity.EXTRA_PID, android.os.Process.myPid());
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        startActivity(i);
    }

    @Override
    protected String[] getArguments() {
        ArrayList<String> a = new ArrayList<>();
        if (hasWide()) a.add("--farm-twin");
        File nf = farmFile("farm_new");
        if (nf.exists() && nf.delete()) a.add("--new-farm");   /* (once: never again on a restart from Recents) */
        return a.toArray(new String[0]);
    }

    @SuppressWarnings("deprecation")
    private String pickMain() {
        String hs = BuildConfig.CAGE_HEIGHTS, ws = BuildConfig.FARM_WIDTHS;
        /* pocket-bunny-cage: no tall heights, only widths - THE WIDE CAGE ONLY, always lying down */
        boolean wideOnly = (hs == null || hs.isEmpty()) && ws != null && !ws.isEmpty();
        if ((hs == null || hs.isEmpty()) && !wideOnly) return "main";
        android.util.DisplayMetrics dm = new android.util.DisplayMetrics();
        getWindowManager().getDefaultDisplay().getRealMetrics(dm);
        float sw = Math.min(dm.widthPixels, dm.heightPixels), sh = Math.max(dm.widthPixels, dm.heightPixels);
        if (wideOnly || farmWide()) {                               /* the wide cage: 720 tall, lying down */
            String bestW = null; float bestC = -1;
            for (String w : BuildConfig.FARM_WIDTHS.split(",")) {
                float fw = Float.parseFloat(w.trim()), fh = 720f;
                float sc = Math.min(sh / fw, sw / fh);
                float cover = (fw * sc * fh * sc) / (sw * sh);
                if (cover > bestC + 1e-4f) { bestC = cover; bestW = w.trim(); }
            }
            android.util.Log.i("pocket-bunny-cage", "screen " + (int) sh + "x" + (int) sw + ": the wide cage " + bestW
                               + "x720 (covers " + Math.round(bestC * 100) + "%)");
            return "main_w" + bestW;
        }
        String best = null; float bestCover = -1;
        for (String h : hs.split(",")) {
            float cw = 410f, ch = Float.parseFloat(h.trim());
            float sc = Math.min(sw / cw, sh / ch);                  /* fit inside, as the sim's scaler (or cover within 3%) */
            float cover = (cw * sc * ch * sc) / (sw * sh);
            if (cover > bestCover + 1e-4f) { bestCover = cover; best = h.trim(); }
        }
        android.util.Log.i("pocket-bunny-cage", "screen " + (int) sw + "x" + (int) sh + ": the tall world 410x" + best
                           + " (covers " + Math.round(bestCover * 100) + "%)");
        return "main_" + best;
    }

    @Override
    protected String[] getLibraries() {
        if (sMain == null) sMain = pickMain();
        return new String[] { "SDL3", sMain };
    }

    /* Android 10 and older: the app is fullscreen from the start. SDL's own switch
     * (the sim's --fullscreen) comes once the game is drawing, and the surface grows
     * under it as the bars go; on Android 7 (a Fire HD6) every frame after that grow
     * was black. So here the bars go before the surface is made, and SDL's "not
     * fullscreen" at start is read as fullscreen: the surface is made at its full
     * size and never changes. (Android 11+ hides the bars in onCreate below.) */
    private static final boolean EARLY_FULLSCREEN = Build.VERSION.SDK_INT < 30;

    @SuppressWarnings("deprecation")
    private void hideBarsOld() {
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN |
            View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);
        getWindow().clearFlags(WindowManager.LayoutParams.FLAG_FORCE_NOT_FULLSCREEN);
    }

    @Override
    protected boolean sendCommand(int command, Object data) {
        if (EARLY_FULLSCREEN && command == COMMAND_CHANGE_WINDOW_STYLE) data = Integer.valueOf(1);
        return super.sendCommand(command, data);
    }

    /* Edge to edge: draw behind the bars and the cutout, bars hidden
     * (swipe to show them for a moment). */
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        if (hasWide())                                               /* the kept shape's way up, before anything is drawn */
            setRequestedOrientation(farmWide() ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE
                                               : ActivityInfo.SCREEN_ORIENTATION_SENSOR_PORTRAIT);
        super.onCreate(savedInstanceState);
        if (EARLY_FULLSCREEN) hideBarsOld();
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode = Build.VERSION.SDK_INT >= 30
                ? WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS
                : WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        if (Build.VERSION.SDK_INT >= 30) {
            getWindow().setDecorFitsSystemWindows(false);
            WindowInsetsController ic = getWindow().getInsetsController();
            if (ic != null) {
                ic.hide(WindowInsets.Type.systemBars());
                ic.setSystemBarsBehavior(
                    WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        }
    }

    private int dp(float v) {
        return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, v, getResources().getDisplayMetrics());
    }

    /* SDL_ShowMessageBox's dialog (the sim's menu and HOW TO PLAY, android_ui.inc), in place
     * of SDL's own: the buttons three to a row (SDL's one row cut the sixth off a landscape
     * phone's dialog), Back or a tap outside answers with the ESCAPE button (SDL's dialog
     * cannot be cancelled), and a long message reads from the left and scrolls. The answer
     * goes back the way SDL's does: messageboxSelection, then a notify on dismiss. */
    @Override
    protected void messageboxCreateAndShow(Bundle args) {
        final String[] texts = args.getStringArray("buttonTexts");
        final int[] ids = args.getIntArray("buttonIds");
        final int[] flags = args.getIntArray("buttonFlags");
        int esc = -1;
        for (int i = 0; i < ids.length; i++) {
            if ((flags[i] & 0x00000002) != 0) esc = ids[i];   /* SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT */
        }
        final int cancelId = esc;

        final AlertDialog dialog = new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert).create();
        dialog.setTitle(args.getString("title"));
        dialog.setCancelable(true);
        dialog.setCanceledOnTouchOutside(true);
        dialog.setOnCancelListener(new DialogInterface.OnCancelListener() {
            @Override
            public void onCancel(DialogInterface d) {
                messageboxSelection[0] = cancelId;
            }
        });
        dialog.setOnDismissListener(new DialogInterface.OnDismissListener() {
            @Override
            public void onDismiss(DialogInterface d) {
                synchronized (messageboxSelection) {
                    messageboxSelection.notify();
                }
            }
        });

        LinearLayout content = new LinearLayout(this);
        content.setOrientation(LinearLayout.VERTICAL);
        content.setPadding(dp(20), dp(8), dp(20), dp(12));

        String msg = args.getString("message");
        if (msg != null && !msg.isEmpty()) {
            TextView message = new TextView(this);
            message.setText(msg);
            message.setTextSize(TypedValue.COMPLEX_UNIT_SP, 16);
            message.setLineSpacing(0, 1.15f);
            int lines = msg.split("\n").length;
            message.setGravity(lines > 2 ? Gravity.START : Gravity.CENTER_HORIZONTAL);
            message.setPadding(0, 0, 0, dp(12));
            content.addView(message);
        }

        final int perRow = 3;
        LinearLayout row = null;
        for (int i = 0; i < texts.length; i++) {
            if (i % perRow == 0) {
                row = new LinearLayout(this);
                row.setOrientation(LinearLayout.HORIZONTAL);
                row.setGravity(Gravity.CENTER);
                content.addView(row, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
            }
            Button b = new Button(this);
            b.setText(texts[i]);
            b.setAllCaps(false);
            final int id = ids[i];
            b.setOnClickListener(new View.OnClickListener() {
                @Override
                public void onClick(View v) {
                    messageboxSelection[0] = id;
                    dialog.dismiss();
                }
            });
            LinearLayout.LayoutParams lp = texts.length == 1
                ? new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT)
                : new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
            lp.setMargins(dp(4), dp(4), dp(4), dp(4));
            row.addView(b, lp);
        }

        ScrollView scroll = new ScrollView(this);
        scroll.addView(content);
        dialog.setView(scroll);
        dialog.show();
    }
}
