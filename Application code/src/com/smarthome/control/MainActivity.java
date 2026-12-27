package com.smarthome.control;

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothSocket;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.PackageManager;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.provider.Settings;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.animation.OvershootInterpolator;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.lang.reflect.Method;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.List;
import java.util.Locale;
import java.util.Set;
import java.util.UUID;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public class MainActivity extends Activity {

    // ---------- palette (blue + white smart-home look) ----------
    static final int BG        = 0xFFEAF2FF;
    static final int CARD      = 0xFFFFFFFF;
    static final int PRIMARY   = 0xFF1E6FFF;
    static final int PRIMARY_D = 0xFF1244C7;
    static final int SOFT      = 0xFFDCEAFF;
    static final int INK       = 0xFF0F1F3D;
    static final int MUTED     = 0xFF6B7C99;
    static final int GREY      = 0xFFE6ECF5;
    static final int NAVY      = 0xFF28344F;
    static final int GREEN     = 0xFF0E9F6E;
    static final int GREEN_BG  = 0xFFD9F5EA;
    static final int ORANGE    = 0xFFD9650F;
    static final int ORANGE_BG = 0xFFFFE9D6;
    static final int RED       = 0xFFE5484D;
    static final int RED_BG    = 0xFFFFE3E4;

    static final UUID SPP = UUID.fromString("00001101-0000-1000-8000-00805F9B34FB");
    static final int REQ_ENABLE_BT = 77;
    static final int REQ_BT_CONNECT = 78;
    static final String CH_ALERT = "temp_alert";
    static final int NOTIF_TEMP = 1;
    static final String PERM_NOTIF = "android.permission.POST_NOTIFICATIONS";

    static final int DISCONNECTED = 0, CONNECTING = 1, CONNECTED = 2;

    // ---------- state ----------
    int link = DISCONNECTED;
    int lamp = -1, plug = -1;          // -1 unknown, 0 off, 1 on
    int lampPending = -1, plugPending = -1;
    int door = -1;                     // -1 unknown, 0 closed, 1 open
    int alarm = 0;
    float temp = Float.NaN;
    int limit = 30;
    String deviceName = "";
    String statusText = "Not connected";

    BluetoothAdapter adapter;
    BluetoothSocket sock;
    OutputStream out;
    volatile boolean userClosing = false;
    final ExecutorService writer = Executors.newSingleThreadExecutor();
    final Handler ui = new Handler();
    SharedPreferences prefs;

    // scanning / pairing
    final List<BluetoothDevice> scanDevs = new ArrayList<BluetoothDevice>();
    final List<String> scanLabels = new ArrayList<String>();
    ArrayAdapter<String> scanAdapter;
    AlertDialog scanDialog;
    BroadcastReceiver scanReceiver, bondReceiver;
    final SimpleDateFormat timeFmt = new SimpleDateFormat("h:mm:ss a", Locale.US);
    final SimpleDateFormat dateFmt = new SimpleDateFormat("EEE, d MMM yyyy", Locale.US);

    // door history: newest last. each entry = {state(0/1), epochMillis}
    final List<long[]> history = new ArrayList<long[]>();

    // ---------- views ----------
    TextView chipText, connStatus, btnConnect, btnDisconnect;
    View chipDot, liveDot;
    TextView tempValue, tempSub, alarmBanner, limitValue;
    TextView lampState, plugState, lampOn, lampOff, plugOn, plugOff;
    TextView lampIcon, plugIcon;
    TextView doorPill, historyClear;
    LinearLayout historyList;

    // =====================================================================
    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        prefs = getSharedPreferences("home", MODE_PRIVATE);
        adapter = BluetoothAdapter.getDefaultAdapter();
        createAlertChannel();
        loadHistory();

        getWindow().setStatusBarColor(BG);
        getWindow().setNavigationBarColor(BG);
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR);

        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(BG);
        ScrollView sv = new ScrollView(this);
        sv.setVerticalScrollBarEnabled(false);
        LinearLayout col = new LinearLayout(this);
        col.setOrientation(LinearLayout.VERTICAL);
        col.setPadding(dp(16), dp(14), dp(16), dp(28));
        sv.addView(col, new ViewGroup.LayoutParams(-1, -2));
        root.addView(sv, new FrameLayout.LayoutParams(-1, -1));
        setContentView(root);

        List<View> blocks = new ArrayList<View>();
        blocks.add(buildHeader());
        blocks.add(buildConnectionCard());
        blocks.add(buildTemperatureCard());
        blocks.add(buildLampCard());
        blocks.add(buildPlugCard());
        blocks.add(buildDoorCard());

        for (int i = 0; i < blocks.size(); i++) {
            View v = blocks.get(i);
            col.addView(v);
            v.setAlpha(0f);
            v.setTranslationY(dp(34));
            v.animate().alpha(1f).translationY(0).setStartDelay(70 * i).setDuration(420).start();
        }
        refreshAll();
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        stopScan();
        unregisterBondReceiver();
        closeLink();
        writer.shutdown();
    }

    // =====================================================================
    // UI building
    // =====================================================================
    View buildHeader() {
        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
        lp.bottomMargin = dp(16);
        row.setLayoutParams(lp);

        ImageView logo = new ImageView(this);
        logo.setImageResource(R.drawable.logo);
        logo.setScaleType(ImageView.ScaleType.FIT_CENTER);
        logo.setElevation(dp(4));
        row.addView(logo, new LinearLayout.LayoutParams(dp(46), dp(46)));
        pressable(logo, 0.9f, 1.08f);

        LinearLayout titles = new LinearLayout(this);
        titles.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams tl = new LinearLayout.LayoutParams(0, -2, 1f);
        tl.leftMargin = dp(12);
        row.addView(titles, tl);
        titles.addView(text("Home Control", 22, INK, true));
        titles.addView(text("My Smart Home", 13, MUTED, false));

        LinearLayout chip = new LinearLayout(this);
        chip.setOrientation(LinearLayout.HORIZONTAL);
        chip.setGravity(Gravity.CENTER_VERTICAL);
        chip.setPadding(dp(12), dp(7), dp(14), dp(7));
        chip.setBackground(rr(CARD, 20, 0, 0));
        chip.setElevation(dp(2));
        chipDot = new View(this);
        chip.addView(chipDot, new LinearLayout.LayoutParams(dp(9), dp(9)));
        chipText = text("Offline", 13, INK, true);
        LinearLayout.LayoutParams ctp = new LinearLayout.LayoutParams(-2, -2);
        ctp.leftMargin = dp(7);
        chip.addView(chipText, ctp);
        row.addView(chip, new LinearLayout.LayoutParams(-2, -2));
        pressable(chip, 0.94f, 1.05f);
        return row;
    }

    View buildConnectionCard() {
        LinearLayout c = card();
        GradientDrawable g = new GradientDrawable(GradientDrawable.Orientation.TL_BR,
                new int[]{0xFF3B8BFF, PRIMARY, PRIMARY_D});
        g.setCornerRadius(dp(26));
        c.setBackground(g);

        LinearLayout top = new LinearLayout(this);
        top.setOrientation(LinearLayout.HORIZONTAL);
        top.setGravity(Gravity.CENTER_VERTICAL);
        c.addView(top);

        TextView ic = iconBubble("\uD83D\uDCF6", 0x33FFFFFF);
        top.addView(ic, new LinearLayout.LayoutParams(dp(46), dp(46)));

        LinearLayout t = new LinearLayout(this);
        t.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams tp = new LinearLayout.LayoutParams(0, -2, 1f);
        tp.leftMargin = dp(12);
        top.addView(t, tp);
        t.addView(text("Bluetooth", 18, Color.WHITE, true));
        connStatus = text("Not connected", 13, 0xCCFFFFFF, false);
        t.addView(connStatus);

        LinearLayout btns = new LinearLayout(this);
        btns.setOrientation(LinearLayout.HORIZONTAL);
        LinearLayout.LayoutParams bp = new LinearLayout.LayoutParams(-1, -2);
        bp.topMargin = dp(16);
        c.addView(btns, bp);

        btnConnect = button("Connect");
        btnDisconnect = button("Disconnect");
        LinearLayout.LayoutParams b1 = new LinearLayout.LayoutParams(0, dp(48), 1f);
        b1.rightMargin = dp(6);
        LinearLayout.LayoutParams b2 = new LinearLayout.LayoutParams(0, dp(48), 1f);
        b2.leftMargin = dp(6);
        btns.addView(btnConnect, b1);
        btns.addView(btnDisconnect, b2);

        btnConnect.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { onConnectClicked(); }
        });
        btnDisconnect.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                if (link == DISCONNECTED) { toast("Already disconnected"); return; }
                disconnectByUser();
            }
        });
        return c;
    }

    View buildTemperatureCard() {
        LinearLayout c = card();
        LinearLayout top = new LinearLayout(this);
        top.setOrientation(LinearLayout.HORIZONTAL);
        top.setGravity(Gravity.CENTER_VERTICAL);
        c.addView(top);
        top.addView(iconBubble("\uD83C\uDF21", SOFT), new LinearLayout.LayoutParams(dp(46), dp(46)));

        LinearLayout t = new LinearLayout(this);
        t.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams tp = new LinearLayout.LayoutParams(0, -2, 1f);
        tp.leftMargin = dp(12);
        top.addView(t, tp);
        t.addView(text("Room temperature", 15, MUTED, true));
        tempSub = text("Waiting for connection", 12, MUTED, false);
        t.addView(tempSub);

        liveDot = new View(this);
        liveDot.setBackground(rr(GREEN, 6, 0, 0));
        top.addView(liveDot, new LinearLayout.LayoutParams(dp(10), dp(10)));

        tempValue = text("--.- \u00B0C", 46, INK, true);
        LinearLayout.LayoutParams vp = new LinearLayout.LayoutParams(-2, -2);
        vp.topMargin = dp(10);
        c.addView(tempValue, vp);

        alarmBanner = text("\u26A0  Temperature above the limit!", 14, RED, true);
        alarmBanner.setBackground(rr(RED_BG, 14, 0, 0));
        alarmBanner.setPadding(dp(14), dp(10), dp(14), dp(10));
        alarmBanner.setVisibility(View.GONE);
        LinearLayout.LayoutParams ap = new LinearLayout.LayoutParams(-1, -2);
        ap.topMargin = dp(10);
        c.addView(alarmBanner, ap);

        // limit row
        LinearLayout lim = new LinearLayout(this);
        lim.setOrientation(LinearLayout.HORIZONTAL);
        lim.setGravity(Gravity.CENTER_VERTICAL);
        lim.setPadding(dp(14), dp(10), dp(10), dp(10));
        lim.setBackground(rr(0xFFF3F7FF, 16, 0, 0));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
        lp.topMargin = dp(14);
        c.addView(lim, lp);

        TextView lab = text("Alert limit", 14, INK, true);
        lim.addView(lab, new LinearLayout.LayoutParams(0, -2, 1f));

        TextView minus = stepper("\u2212");
        limitValue = text("30\u00B0C", 16, INK, true);
        limitValue.setGravity(Gravity.CENTER);
        TextView plus = stepper("+");
        TextView set = button("Set");
        styleBtn(set, PRIMARY, 0, Color.WHITE);
        lim.addView(minus, new LinearLayout.LayoutParams(dp(34), dp(34)));
        lim.addView(limitValue, new LinearLayout.LayoutParams(dp(58), -2));
        lim.addView(plus, new LinearLayout.LayoutParams(dp(34), dp(34)));
        LinearLayout.LayoutParams sp = new LinearLayout.LayoutParams(dp(56), dp(34));
        sp.leftMargin = dp(8);
        lim.addView(set, sp);

        minus.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { limit--; refreshAll(); }
        });
        plus.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { limit++; refreshAll(); }
        });
        set.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                if (link != CONNECTED) { toast("Connect to the board first"); return; }
                send("LIMIT:" + limit);
                toast("Limit sent: " + limit + "\u00B0C");
            }
        });
        return c;
    }

    // The two relay channels are wired swapped on the board:
    // LAMP: now drives the socket and PLUG: now drives the lamp.
    // This card shows the LAMP channel as "Socket".
    View buildLampCard() {
        LinearLayout c = card();
        LinearLayout top = new LinearLayout(this);
        top.setOrientation(LinearLayout.HORIZONTAL);
        top.setGravity(Gravity.CENTER_VERTICAL);
        c.addView(top);
        lampIcon = iconBubble("\uD83D\uDD0C", SOFT);
        top.addView(lampIcon, new LinearLayout.LayoutParams(dp(46), dp(46)));
        LinearLayout t = new LinearLayout(this);
        t.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams tp = new LinearLayout.LayoutParams(0, -2, 1f);
        tp.leftMargin = dp(12);
        top.addView(t, tp);
        t.addView(text("Socket", 18, INK, true));
        lampState = text("Not connected", 13, MUTED, false);
        t.addView(lampState);

        LinearLayout btns = new LinearLayout(this);
        LinearLayout.LayoutParams bp = new LinearLayout.LayoutParams(-1, -2);
        bp.topMargin = dp(16);
        c.addView(btns, bp);
        lampOn = button("ON");
        lampOff = button("OFF");
        LinearLayout.LayoutParams b1 = new LinearLayout.LayoutParams(0, dp(48), 1f);
        b1.rightMargin = dp(6);
        LinearLayout.LayoutParams b2 = new LinearLayout.LayoutParams(0, dp(48), 1f);
        b2.leftMargin = dp(6);
        btns.addView(lampOn, b1);
        btns.addView(lampOff, b2);
        lampOn.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { setLamp(1); }
        });
        lampOff.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { setLamp(0); }
        });
        return c;
    }

    // This card shows the PLUG channel as "Lamp".
    View buildPlugCard() {
        LinearLayout c = card();
        LinearLayout top = new LinearLayout(this);
        top.setOrientation(LinearLayout.HORIZONTAL);
        top.setGravity(Gravity.CENTER_VERTICAL);
        c.addView(top);
        plugIcon = iconBubble("\uD83D\uDCA1", SOFT);
        top.addView(plugIcon, new LinearLayout.LayoutParams(dp(46), dp(46)));
        LinearLayout t = new LinearLayout(this);
        t.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams tp = new LinearLayout.LayoutParams(0, -2, 1f);
        tp.leftMargin = dp(12);
        top.addView(t, tp);
        t.addView(text("Lamp", 18, INK, true));
        plugState = text("Not connected", 13, MUTED, false);
        t.addView(plugState);

        LinearLayout btns = new LinearLayout(this);
        LinearLayout.LayoutParams bp = new LinearLayout.LayoutParams(-1, -2);
        bp.topMargin = dp(16);
        c.addView(btns, bp);
        plugOn = button("ON");
        plugOff = button("OFF");
        LinearLayout.LayoutParams b1 = new LinearLayout.LayoutParams(0, dp(48), 1f);
        b1.rightMargin = dp(6);
        LinearLayout.LayoutParams b2 = new LinearLayout.LayoutParams(0, dp(48), 1f);
        b2.leftMargin = dp(6);
        btns.addView(plugOn, b1);
        btns.addView(plugOff, b2);
        plugOn.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { setPlug(1); }
        });
        plugOff.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { setPlug(0); }
        });
        return c;
    }

    View buildDoorCard() {
        LinearLayout c = card();
        LinearLayout top = new LinearLayout(this);
        top.setOrientation(LinearLayout.HORIZONTAL);
        top.setGravity(Gravity.CENTER_VERTICAL);
        c.addView(top);
        top.addView(iconBubble("\uD83D\uDEAA", SOFT), new LinearLayout.LayoutParams(dp(46), dp(46)));
        LinearLayout t = new LinearLayout(this);
        t.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams tp = new LinearLayout.LayoutParams(0, -2, 1f);
        tp.leftMargin = dp(12);
        top.addView(t, tp);
        t.addView(text("Door", 18, INK, true));
        t.addView(text("Magnetic door sensor", 13, MUTED, false));
        doorPill = text("UNKNOWN", 13, MUTED, true);
        doorPill.setGravity(Gravity.CENTER);
        doorPill.setPadding(dp(14), dp(7), dp(14), dp(7));
        top.addView(doorPill, new LinearLayout.LayoutParams(-2, -2));

        View div = new View(this);
        div.setBackgroundColor(GREY);
        LinearLayout.LayoutParams dv = new LinearLayout.LayoutParams(-1, dp(1));
        dv.topMargin = dp(16);
        dv.bottomMargin = dp(12);
        c.addView(div, dv);

        LinearLayout hh = new LinearLayout(this);
        hh.setOrientation(LinearLayout.HORIZONTAL);
        hh.setGravity(Gravity.CENTER_VERTICAL);
        c.addView(hh);
        hh.addView(text("History", 15, INK, true), new LinearLayout.LayoutParams(0, -2, 1f));
        historyClear = text("Clear", 13, PRIMARY, true);
        historyClear.setPadding(dp(12), dp(6), dp(12), dp(6));
        historyClear.setClickable(true);
        historyClear.setBackground(rr(SOFT, 14, 0, 0));
        pressable(historyClear, 0.92f, 1.06f);
        hh.addView(historyClear);
        historyClear.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                new AlertDialog.Builder(MainActivity.this, android.R.style.Theme_Material_Light_Dialog_Alert)
                        .setTitle("Clear door history?")
                        .setMessage("All saved door events will be deleted from this phone.")
                        .setPositiveButton("Clear", new DialogInterface.OnClickListener() {
                            public void onClick(DialogInterface d, int w) {
                                history.clear();
                                saveHistory();
                                refreshHistory();
                            }
                        })
                        .setNegativeButton("Cancel", null)
                        .show();
            }
        });

        historyList = new LinearLayout(this);
        historyList.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams hp = new LinearLayout.LayoutParams(-1, -2);
        hp.topMargin = dp(8);
        c.addView(historyList, hp);
        return c;
    }

    // ---------- small view helpers ----------
    LinearLayout card() {
        LinearLayout c = new LinearLayout(this);
        c.setOrientation(LinearLayout.VERTICAL);
        c.setPadding(dp(18), dp(18), dp(18), dp(18));
        c.setBackground(rr(CARD, 26, 0, 0));
        c.setElevation(dp(4));
        c.setClickable(true);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
        lp.bottomMargin = dp(14);
        c.setLayoutParams(lp);
        pressable(c, 0.985f, 1.015f);
        return c;
    }

    TextView text(String s, float sp, int color, boolean bold) {
        TextView t = new TextView(this);
        t.setText(s);
        t.setTextSize(TypedValue.COMPLEX_UNIT_SP, sp);
        t.setTextColor(color);
        t.setTypeface(Typeface.create(bold ? "sans-serif-medium" : "sans-serif", bold ? Typeface.BOLD : Typeface.NORMAL));
        t.setIncludeFontPadding(false);
        return t;
    }

    TextView iconBubble(String emoji, int bg) {
        TextView t = new TextView(this);
        t.setText(emoji);
        t.setTextSize(TypedValue.COMPLEX_UNIT_SP, 22);
        t.setGravity(Gravity.CENTER);
        t.setBackground(rr(bg, 23, 0, 0));
        return t;
    }

    TextView button(String label) {
        TextView b = text(label, 15, Color.WHITE, true);
        b.setGravity(Gravity.CENTER);
        b.setClickable(true);
        b.setAllCaps(false);
        styleBtn(b, PRIMARY, 0, Color.WHITE);
        pressable(b, 0.94f, 1.04f);
        return b;
    }

    TextView stepper(String s) {
        TextView t = text(s, 20, PRIMARY, true);
        t.setGravity(Gravity.CENTER);
        t.setClickable(true);
        t.setBackground(rr(Color.WHITE, 17, 0, 0));
        pressable(t, 0.88f, 1.1f);
        return t;
    }

    void styleBtn(TextView b, int fill, int stroke, int textColor) {
        b.setBackground(rr(fill, 16, stroke == 0 ? 0 : 2, stroke));
        b.setTextColor(textColor);
    }

    GradientDrawable rr(int color, float radiusDp, int strokeDp, int strokeColor) {
        GradientDrawable g = new GradientDrawable();
        g.setColor(color);
        g.setCornerRadius(dp(radiusDp));
        if (strokeDp > 0) g.setStroke(dp(strokeDp), strokeColor);
        return g;
    }

    // press-in + hover-grow feedback (touch, mouse, stylus)
    void pressable(final View v, final float pressScale, final float hoverScale) {
        v.setOnTouchListener(new View.OnTouchListener() {
            public boolean onTouch(View view, MotionEvent e) {
                int a = e.getActionMasked();
                if (a == MotionEvent.ACTION_DOWN) {
                    view.animate().scaleX(pressScale).scaleY(pressScale).setDuration(90).start();
                } else if (a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_CANCEL) {
                    view.animate().scaleX(1f).scaleY(1f).setDuration(260)
                            .setInterpolator(new OvershootInterpolator(2.2f)).start();
                }
                return false;
            }
        });
        v.setOnHoverListener(new View.OnHoverListener() {
            public boolean onHover(View view, MotionEvent e) {
                int a = e.getActionMasked();
                if (a == MotionEvent.ACTION_HOVER_ENTER) {
                    view.animate().scaleX(hoverScale).scaleY(hoverScale).translationZ(dp(6)).setDuration(160).start();
                } else if (a == MotionEvent.ACTION_HOVER_EXIT) {
                    view.animate().scaleX(1f).scaleY(1f).translationZ(0f).setDuration(200).start();
                }
                return false;
            }
        });
    }

    int dp(float v) {
        return (int) (v * getResources().getDisplayMetrics().density + 0.5f);
    }

    void toast(String s) {
        Toast.makeText(this, s, Toast.LENGTH_SHORT).show();
    }

    // =====================================================================
    // Rendering from state
    // =====================================================================
    void refreshAll() {
        boolean on = link == CONNECTED;

        // header chip + connection card
        int dotColor = on ? GREEN : (link == CONNECTING ? 0xFFF5A524 : 0xFFB3BFD4);
        chipDot.setBackground(rr(dotColor, 6, 0, 0));
        chipText.setText(on ? "Online" : (link == CONNECTING ? "Connecting" : "Offline"));
        connStatus.setText(statusText);
        styleBtn(btnConnect, Color.WHITE, 0, PRIMARY);
        btnConnect.setAlpha(link == DISCONNECTED ? 1f : 0.55f);
        styleBtn(btnDisconnect, 0x26FFFFFF, 0, Color.WHITE);
        btnDisconnect.setBackground(rr(0x26FFFFFF, 16, 2, 0x99FFFFFF));
        btnDisconnect.setAlpha(link == DISCONNECTED ? 0.55f : 1f);
        btnConnect.setText(link == CONNECTING ? "Connecting\u2026" : "Connect");

        // temperature
        if (on && !Float.isNaN(temp)) {
            tempValue.setText(String.format(Locale.US, "%.1f \u00B0C", temp));
            tempSub.setText("Live \u2022 updates every second");
        } else {
            tempValue.setText("--.- \u00B0C");
            tempSub.setText(on ? "Waiting for sensor\u2026" : "Waiting for connection");
        }
        tempValue.setTextColor(alarm == 1 && on ? RED : INK);
        alarmBanner.setVisibility(alarm == 1 && on ? View.VISIBLE : View.GONE);
        liveDot.setVisibility(on ? View.VISIBLE : View.INVISIBLE);
        limitValue.setText(limit + "\u00B0C");

        // Relay channels are swapped: LAMP -> Socket card, PLUG -> Lamp card
        paintSwitch(lampState, lampOn, lampOff, lampIcon, lamp, lampPending, 0xFFFFF0B3);
        paintSwitch(plugState, plugOn, plugOff, plugIcon, plug, plugPending, 0xFFBFD8FF);

        // door
        if (!on || door < 0) {
            doorPill.setText("UNKNOWN");
            doorPill.setTextColor(MUTED);
            doorPill.setBackground(rr(GREY, 16, 0, 0));
        } else if (door == 1) {
            doorPill.setText("OPEN");
            doorPill.setTextColor(ORANGE);
            doorPill.setBackground(rr(ORANGE_BG, 16, 0, 0));
        } else {
            doorPill.setText("CLOSED");
            doorPill.setTextColor(GREEN);
            doorPill.setBackground(rr(GREEN_BG, 16, 0, 0));
        }
        refreshHistory();
    }

    void paintSwitch(TextView state, TextView bOn, TextView bOff, TextView icon,
                     int value, int pending, int glow) {
        boolean on = link == CONNECTED;
        if (!on) {
            state.setText("Not connected");
            state.setTextColor(MUTED);
            styleBtn(bOn, GREY, 0, MUTED);
            styleBtn(bOff, GREY, 0, MUTED);
            icon.setBackground(rr(SOFT, 23, 0, 0));
            return;
        }
        if (value < 0) {
            state.setText(pending >= 0 ? "Sending\u2026" : "State unknown");
            state.setTextColor(MUTED);
            styleBtn(bOn, Color.WHITE, PRIMARY, PRIMARY);
            styleBtn(bOff, Color.WHITE, PRIMARY, PRIMARY);
            icon.setBackground(rr(SOFT, 23, 0, 0));
            return;
        }
        state.setText(pending >= 0 ? "Sending\u2026" : (value == 1 ? "Currently ON" : "Currently OFF"));
        state.setTextColor(value == 1 ? PRIMARY : MUTED);
        if (value == 1) {
            styleBtn(bOn, PRIMARY, 0, Color.WHITE);
            styleBtn(bOff, Color.WHITE, 0xFFB7C6E0, MUTED);
            icon.setBackground(rr(glow, 23, 0, 0));
        } else {
            styleBtn(bOn, Color.WHITE, PRIMARY, PRIMARY);
            styleBtn(bOff, NAVY, 0, Color.WHITE);
            icon.setBackground(rr(SOFT, 23, 0, 0));
        }
    }

    void refreshHistory() {
        historyList.removeAllViews();
        historyClear.setVisibility(history.isEmpty() ? View.GONE : View.VISIBLE);
        if (history.isEmpty()) {
            TextView e = text("No door activity yet", 13, MUTED, false);
            e.setPadding(0, dp(6), 0, dp(2));
            historyList.addView(e);
            return;
        }
        int shown = 0;
        for (int i = history.size() - 1; i >= 0 && shown < 40; i--, shown++) {
            long[] h = history.get(i);
            boolean open = h[0] == 1;
            LinearLayout r = new LinearLayout(this);
            r.setOrientation(LinearLayout.HORIZONTAL);
            r.setGravity(Gravity.CENTER_VERTICAL);
            r.setPadding(dp(12), dp(11), dp(12), dp(11));
            r.setBackground(rr(i % 2 == 0 ? 0xFFF3F7FF : Color.WHITE, 14, 0, 0));
            View dot = new View(this);
            dot.setBackground(rr(open ? ORANGE : GREEN, 6, 0, 0));
            r.addView(dot, new LinearLayout.LayoutParams(dp(10), dp(10)));
            TextView what = text(open ? "Door opened" : "Door closed", 14, INK, true);
            LinearLayout.LayoutParams wp = new LinearLayout.LayoutParams(0, -2, 1f);
            wp.leftMargin = dp(12);
            r.addView(what, wp);
            LinearLayout when = new LinearLayout(this);
            when.setOrientation(LinearLayout.VERTICAL);
            when.setGravity(Gravity.RIGHT);
            Date dt = new Date(h[1]);
            TextView tm = text(timeFmt.format(dt), 14, INK, true);
            tm.setGravity(Gravity.RIGHT);
            TextView dd = text(dateFmt.format(dt), 11, MUTED, false);
            dd.setGravity(Gravity.RIGHT);
            when.addView(tm);
            when.addView(dd);
            r.addView(when);
            historyList.addView(r);
        }
    }

    // =====================================================================
    // Relay commands (ignore a press that matches the saved state)
    // setLamp() drives the LAMP channel (now the socket),
    // setPlug() drives the PLUG channel (now the lamp).
    // =====================================================================
    void setLamp(int target) {
        if (link != CONNECTED) { toast("Connect to the board first"); return; }
        if (lamp == target || lampPending == target) return;     // already in that state: do nothing
        lampPending = target;
        send("LAMP:" + target);
        ui.postDelayed(new Runnable() {
            public void run() { if (lampPending >= 0) { lampPending = -1; refreshAll(); } }
        }, 2500);
        refreshAll();
    }

    void setPlug(int target) {
        if (link != CONNECTED) { toast("Connect to the board first"); return; }
        if (plug == target || plugPending == target) return;
        plugPending = target;
        send("PLUG:" + target);
        ui.postDelayed(new Runnable() {
            public void run() { if (plugPending >= 0) { plugPending = -1; refreshAll(); } }
        }, 2500);
        refreshAll();
    }

    // =====================================================================
    // Bluetooth connect flow
    // =====================================================================
    void onConnectClicked() {
        if (link != DISCONNECTED) { toast(link == CONNECTING ? "Connecting\u2026" : "Already connected"); return; }
        if (adapter == null) {
            statusText = "This phone has no Bluetooth";
            refreshAll();
            toast("Bluetooth is not available on this device");
            return;
        }
        new AlertDialog.Builder(this, android.R.style.Theme_Material_Light_Dialog_Alert)
                .setTitle("Connect via Bluetooth")
                .setMessage("Home Control wants to use Bluetooth to connect to your home controller (HC-05).")
                .setCancelable(false)
                .setPositiveButton("Allow", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface d, int w) {
                        String[] miss = missingPermissions();
                        if (miss.length == 0) {
                            ensureBluetoothOn();
                        } else {
                            statusText = "Waiting for permissions\u2026";
                            refreshAll();
                            requestPermissions(miss, REQ_BT_CONNECT);
                        }
                    }
                })
                .setNegativeButton("Don't allow", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface d, int w) {
                        statusText = "Bluetooth access not allowed";
                        refreshAll();
                        toast("Bluetooth access was not allowed");
                    }
                })
                .show();
    }

    // ---------- runtime permissions ----------
    // Android 12+ : BLUETOOTH_CONNECT (talk to devices) + BLUETOOTH_SCAN (find devices)
    // Android 6-11: ACCESS_FINE_LOCATION is required for scanning
    boolean granted(String perm) {
        return Build.VERSION.SDK_INT < Build.VERSION_CODES.M
                || checkSelfPermission(perm) == PackageManager.PERMISSION_GRANTED;
    }

    String[] missingPermissions() {
        List<String> need = new ArrayList<String>();
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            if (!granted(Manifest.permission.BLUETOOTH_CONNECT)) need.add(Manifest.permission.BLUETOOTH_CONNECT);
            if (!granted(Manifest.permission.BLUETOOTH_SCAN)) need.add(Manifest.permission.BLUETOOTH_SCAN);
        } else if (!granted(Manifest.permission.ACCESS_FINE_LOCATION)) {
            need.add(Manifest.permission.ACCESS_FINE_LOCATION);
        }
        if (Build.VERSION.SDK_INT >= 33 && !granted(PERM_NOTIF)) need.add(PERM_NOTIF);
        return need.toArray(new String[0]);
    }

    boolean canNotify() {
        return Build.VERSION.SDK_INT < 33 || granted(PERM_NOTIF);
    }

    boolean canConnectBt() {
        return Build.VERSION.SDK_INT < Build.VERSION_CODES.S
                || granted(Manifest.permission.BLUETOOTH_CONNECT);
    }

    boolean canScan() {
        return Build.VERSION.SDK_INT >= Build.VERSION_CODES.S
                ? granted(Manifest.permission.BLUETOOTH_SCAN)
                : granted(Manifest.permission.ACCESS_FINE_LOCATION);
    }

    @Override
    public void onRequestPermissionsResult(int req, String[] perms, int[] res) {
        super.onRequestPermissionsResult(req, perms, res);
        if (req == REQ_BT_CONNECT) {
            if (canConnectBt()) {
                if (!canScan()) toast("Scan permission denied \u2013 showing paired devices only");
                else if (!canNotify()) toast("Notifications are off \u2013 temperature alerts will only show inside the app");
                ensureBluetoothOn();
            } else {
                statusText = "Nearby devices permission denied";
                refreshAll();
                toast("Allow \"Nearby devices\" to connect to the HC-05");
            }
        }
    }

    // getName() throws SecurityException without BLUETOOTH_CONNECT on Android 12+
    String nameOf(BluetoothDevice d) {
        try { return d.getName(); } catch (SecurityException se) { return null; }
    }

    void ensureBluetoothOn() {
        try {
            if (!adapter.isEnabled()) {
                startActivityForResult(new Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE), REQ_ENABLE_BT);
                return;
            }
        } catch (SecurityException se) {
            statusText = "Bluetooth permission missing";
            refreshAll();
            return;
        }
        pickDevice();
    }

    @Override
    protected void onActivityResult(int req, int res, Intent data) {
        super.onActivityResult(req, res, data);
        if (req == REQ_ENABLE_BT) {
            if (res == RESULT_OK) {
                pickDevice();
            } else {
                statusText = "Bluetooth is turned off";
                refreshAll();
                toast("Turn Bluetooth on to connect");
            }
        }
    }

    // =====================================================================
    // Device list: paired devices + live scan of nearby devices
    // =====================================================================
    int bondOf(BluetoothDevice d) {
        try { return d.getBondState(); } catch (SecurityException se) { return BluetoothDevice.BOND_NONE; }
    }

    String labelOf(BluetoothDevice d) {
        String n = nameOf(d);
        return (n == null ? "Unknown device" : n) + "\n" + d.getAddress()
                + (bondOf(d) == BluetoothDevice.BOND_BONDED ? "   \u2022 Paired" : "");
    }

    void addScanDevice(BluetoothDevice d) {
        for (int i = 0; i < scanDevs.size(); i++) {
            if (scanDevs.get(i).getAddress().equals(d.getAddress())) {
                scanLabels.set(i, labelOf(d));            // refresh name if it was unknown
                if (scanAdapter != null) scanAdapter.notifyDataSetChanged();
                return;
            }
        }
        scanDevs.add(d);
        scanLabels.add(labelOf(d));
        if (scanAdapter != null) scanAdapter.notifyDataSetChanged();
    }

    @SuppressWarnings("deprecation")
    BluetoothDevice deviceFrom(Intent i) {
        return i.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE);
    }

    void pickDevice() {
        stopScan();
        scanDevs.clear();
        scanLabels.clear();
        try {
            Set<BluetoothDevice> bonded = adapter.getBondedDevices();
            if (bonded != null) for (BluetoothDevice d : bonded) addScanDevice(d);
        } catch (SecurityException se) {
            statusText = "Bluetooth permission missing";
            refreshAll();
            return;
        }

        scanAdapter = new ArrayAdapter<String>(this, android.R.layout.simple_list_item_1, scanLabels);
        scanDialog = new AlertDialog.Builder(this, android.R.style.Theme_Material_Light_Dialog_Alert)
                .setTitle(canScan() ? "Scanning\u2026" : "Paired devices")
                .setAdapter(scanAdapter, new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface d, int which) {
                        BluetoothDevice dev = scanDevs.get(which);
                        stopScan();
                        onDeviceChosen(dev);
                    }
                })
                .setNeutralButton("Rescan", null)
                .setNegativeButton("Cancel", null)
                .create();
        scanDialog.setOnDismissListener(new DialogInterface.OnDismissListener() {
            public void onDismiss(DialogInterface d) { stopScan(); }
        });
        scanDialog.show();

        Button rescan = scanDialog.getButton(AlertDialog.BUTTON_NEUTRAL);
        if (canScan()) {
            rescan.setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) { startScan(); }
            });
            startScan();
        } else {
            rescan.setEnabled(false);
        }
    }

    void startScan() {
        if (!canScan()) return;
        try {
            if (adapter.isDiscovering()) adapter.cancelDiscovery();
            if (scanReceiver == null) {
                scanReceiver = new BroadcastReceiver() {
                    public void onReceive(Context c, Intent i) {
                        String a = i.getAction();
                        if (BluetoothDevice.ACTION_FOUND.equals(a)) {
                            BluetoothDevice d = deviceFrom(i);
                            if (d != null) addScanDevice(d);
                        } else if (BluetoothAdapter.ACTION_DISCOVERY_FINISHED.equals(a)) {
                            if (scanDialog != null) scanDialog.setTitle("Choose your HC-05");
                        }
                    }
                };
                IntentFilter f = new IntentFilter(BluetoothDevice.ACTION_FOUND);
                f.addAction(BluetoothAdapter.ACTION_DISCOVERY_FINISHED);
                registerReceiver(scanReceiver, f);
            }
            boolean started = adapter.startDiscovery();
            if (scanDialog != null) scanDialog.setTitle(started ? "Scanning\u2026" : "Choose your HC-05");
            if (!started) toast("Could not start scanning");
        } catch (SecurityException se) {
            toast("Scan permission missing");
        }
    }

    // must be called before connecting: an active scan makes connect() slow/fail
    void stopScan() {
        try {
            if (adapter != null && adapter.isDiscovering()) adapter.cancelDiscovery();
        } catch (SecurityException ignore) { }
        if (scanReceiver != null) {
            try { unregisterReceiver(scanReceiver); } catch (IllegalArgumentException ignore) { }
            scanReceiver = null;
        }
    }

    // =====================================================================
    // Pairing (for devices found by scanning that are not paired yet)
    // =====================================================================
    void onDeviceChosen(final BluetoothDevice dev) {
        if (bondOf(dev) == BluetoothDevice.BOND_BONDED) { connectTo(dev); return; }

        String n = nameOf(dev);
        link = CONNECTING;
        statusText = "Pairing with " + (n == null ? dev.getAddress() : n) + "\u2026 (PIN 1234 or 0000)";
        refreshAll();

        unregisterBondReceiver();
        bondReceiver = new BroadcastReceiver() {
            public void onReceive(Context c, Intent i) {
                if (!BluetoothDevice.ACTION_BOND_STATE_CHANGED.equals(i.getAction())) return;
                BluetoothDevice d = deviceFrom(i);
                if (d == null || !d.getAddress().equals(dev.getAddress())) return;
                int st = i.getIntExtra(BluetoothDevice.EXTRA_BOND_STATE, BluetoothDevice.BOND_NONE);
                int prev = i.getIntExtra(BluetoothDevice.EXTRA_PREVIOUS_BOND_STATE, BluetoothDevice.BOND_NONE);
                if (st == BluetoothDevice.BOND_BONDED) {
                    unregisterBondReceiver();
                    link = DISCONNECTED;
                    connectTo(dev);
                } else if (st == BluetoothDevice.BOND_NONE && prev == BluetoothDevice.BOND_BONDING) {
                    unregisterBondReceiver();
                    link = DISCONNECTED;
                    statusText = "Pairing failed or was cancelled";
                    refreshAll();
                    toast("Pairing failed");
                }
            }
        };
        registerReceiver(bondReceiver, new IntentFilter(BluetoothDevice.ACTION_BOND_STATE_CHANGED));

        boolean ok;
        try { ok = dev.createBond(); } catch (SecurityException se) { ok = false; }
        if (!ok) {
            unregisterBondReceiver();
            link = DISCONNECTED;
            statusText = "Could not start pairing";
            refreshAll();
            toast("Could not start pairing");
        }
    }

    void unregisterBondReceiver() {
        if (bondReceiver != null) {
            try { unregisterReceiver(bondReceiver); } catch (IllegalArgumentException ignore) { }
            bondReceiver = null;
        }
    }

    void connectTo(final BluetoothDevice dev) {
        String n = nameOf(dev);
        deviceName = n == null ? dev.getAddress() : n;
        link = CONNECTING;
        userClosing = false;
        statusText = "Connecting to " + deviceName + "\u2026";
        refreshAll();

        new Thread(new Runnable() {
            public void run() {
                BluetoothSocket s = null;
                try {
                    try {
                        s = dev.createRfcommSocketToServiceRecord(SPP);
                        s.connect();
                    } catch (IOException first) {
                        try { if (s != null) s.close(); } catch (IOException ignore) { }
                        Method m = dev.getClass().getMethod("createRfcommSocket", new Class[]{int.class});
                        s = (BluetoothSocket) m.invoke(dev, 1);
                        s.connect();
                    }
                    final BluetoothSocket fs = s;
                    sock = fs;
                    out = fs.getOutputStream();
                    runOnUiThread(new Runnable() {
                        public void run() {
                            link = CONNECTED;
                            statusText = "Connected to " + deviceName;
                            temp = Float.NaN;
                            alarm = 0;
                            refreshAll();
                            toast("Connected");
                            send("STATUS?");
                        }
                    });
                    readLoop(fs);
                } catch (Exception e) {
                    try { if (s != null) s.close(); } catch (IOException ignore) { }
                    runOnUiThread(new Runnable() {
                        public void run() {
                            if (link == CONNECTING) {
                                link = DISCONNECTED;
                                statusText = "Could not connect. Is the HC-05 powered?";
                                refreshAll();
                                toast("Connection failed");
                            }
                        }
                    });
                }
            }
        }).start();
    }

    void readLoop(BluetoothSocket fs) {
        try {
            InputStream is = fs.getInputStream();
            StringBuilder sb = new StringBuilder();
            int b;
            while ((b = is.read()) != -1) {
                char c = (char) b;
                if (c == '\n') {
                    final String line = sb.toString().trim();
                    sb.setLength(0);
                    if (line.length() > 0) {
                        runOnUiThread(new Runnable() {
                            public void run() { handleLine(line); }
                        });
                    }
                } else if (c != '\r' && sb.length() < 120) {
                    sb.append(c);
                }
            }
        } catch (IOException ignore) {
        }
        if (!userClosing && sock == fs) {
            runOnUiThread(new Runnable() {
                public void run() {
                    if (link == CONNECTED) {
                        resetState("Connection lost");
                        toast("Connection lost");
                    }
                }
            });
        }
    }

    void send(final String line) {
        final OutputStream o = out;
        if (o == null) return;
        writer.execute(new Runnable() {
            public void run() {
                try {
                    o.write((line + "\n").getBytes("US-ASCII"));
                    o.flush();
                } catch (IOException ignore) { }
            }
        });
    }

    void disconnectByUser() {
        userClosing = true;
        closeLink();
        resetState("Disconnected");
        toast("Disconnected");
    }

    void closeLink() {
        final BluetoothSocket s = sock;
        sock = null;
        out = null;
        if (s != null) {
            new Thread(new Runnable() {
                public void run() { try { s.close(); } catch (IOException ignore) { } }
            }).start();
        }
    }

    void resetState(String status) {
        link = DISCONNECTED;
        statusText = status;
        lamp = -1; plug = -1;
        lampPending = -1; plugPending = -1;
        door = -1;
        alarm = 0;
        temp = Float.NaN;
        refreshAll();
    }

    // =====================================================================
    // Messages from the board
    // =====================================================================
    void handleLine(String l) {
        try {
            if (l.startsWith("TEMP:")) {
                temp = Float.parseFloat(l.substring(5));
                pulseLive();
            } else if (l.equals("DOOR:OPEN")) {
                onDoor(1);
            } else if (l.equals("DOOR:CLOSED")) {
                onDoor(0);
            } else if (l.startsWith("ALARM:")) {
                int newAlarm = l.endsWith("1") ? 1 : 0;
                if (newAlarm == 1 && alarm == 0) showTempNotification();   // only on 0 -> 1
                else if (newAlarm == 0) cancelTempNotification();
                alarm = newAlarm;
            } else if (l.startsWith("ACK:LIMIT:")) {
                limit = Integer.parseInt(l.substring(10));
            } else {
                String s = l.startsWith("ACK:") ? l.substring(4) : l;
                if (s.equals("LAMP:1") || s.equals("LAMP:0")) {
                    lamp = s.endsWith("1") ? 1 : 0;
                    lampPending = -1;
                } else if (s.equals("PLUG:1") || s.equals("PLUG:0")) {
                    plug = s.endsWith("1") ? 1 : 0;
                    plugPending = -1;
                }
            }
        } catch (NumberFormatException ignore) {
        }
        refreshAll();
    }

    void onDoor(int state) {
        door = state;
        long[] last = history.isEmpty() ? null : history.get(history.size() - 1);
        if (last == null || last[0] != state) {      // log only real changes
            history.add(new long[]{state, System.currentTimeMillis()});
            while (history.size() > 100) history.remove(0);
            saveHistory();
        }
    }

    // =====================================================================
    // Temperature-limit notification
    // =====================================================================
    void createAlertChannel() {
        if (Build.VERSION.SDK_INT >= 26) {
            NotificationChannel ch = new NotificationChannel(CH_ALERT, "Temperature alerts",
                    NotificationManager.IMPORTANCE_HIGH);
            ch.setDescription("Alerts when the room temperature goes above the limit");
            ch.enableVibration(true);
            NotificationManager nm = (NotificationManager) getSystemService(NOTIFICATION_SERVICE);
            if (nm != null) nm.createNotificationChannel(ch);
        }
    }

    @SuppressWarnings("deprecation")
    void showTempNotification() {
        if (!canNotify()) return;
        try {
            NotificationManager nm = (NotificationManager) getSystemService(NOTIFICATION_SERVICE);
            if (nm == null) return;
            Intent open = new Intent(this, MainActivity.class);
            open.setFlags(Intent.FLAG_ACTIVITY_CLEAR_TOP | Intent.FLAG_ACTIVITY_SINGLE_TOP);
            int flags = PendingIntent.FLAG_UPDATE_CURRENT
                    | (Build.VERSION.SDK_INT >= 23 ? PendingIntent.FLAG_IMMUTABLE : 0);
            PendingIntent pi = PendingIntent.getActivity(this, 0, open, flags);

            String now = Float.isNaN(temp) ? "above the limit"
                    : String.format(Locale.US, "%.1f \u00B0C", temp);
            String body = "Room temperature is " + now + " (limit " + limit + " \u00B0C)";

            Notification.Builder b = Build.VERSION.SDK_INT >= 26
                    ? new Notification.Builder(this, CH_ALERT)
                    : new Notification.Builder(this);
            b.setSmallIcon(android.R.drawable.ic_dialog_alert)
                    .setContentTitle("\u26A0 Temperature alert")
                    .setContentText(body)
                    .setContentIntent(pi)
                    .setAutoCancel(true);
            if (Build.VERSION.SDK_INT < 26) {
                b.setPriority(Notification.PRIORITY_HIGH);
                b.setDefaults(Notification.DEFAULT_ALL);
            }
            nm.notify(NOTIF_TEMP, b.build());
        } catch (SecurityException ignore) { }
    }

    void cancelTempNotification() {
        NotificationManager nm = (NotificationManager) getSystemService(NOTIFICATION_SERVICE);
        if (nm != null) nm.cancel(NOTIF_TEMP);
    }

    void pulseLive() {
        liveDot.setAlpha(1f);
        liveDot.animate().alpha(0.25f).setDuration(700).start();
    }

    // =====================================================================
    // Door history storage
    // =====================================================================
    void saveHistory() {
        StringBuilder sb = new StringBuilder();
        for (long[] h : history) sb.append(h[0]).append(',').append(h[1]).append(';');
        prefs.edit().putString("door_history", sb.toString()).apply();
    }

    void loadHistory() {
        history.clear();
        String raw = prefs.getString("door_history", "");
        if (raw.length() == 0) return;
        for (String part : raw.split(";")) {
            String[] kv = part.split(",");
            if (kv.length == 2) {
                try {
                    history.add(new long[]{Long.parseLong(kv[0]), Long.parseLong(kv[1])});
                } catch (NumberFormatException ignore) { }
            }
        }
    }
}
