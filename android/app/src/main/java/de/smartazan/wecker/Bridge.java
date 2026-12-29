package de.smartazan.wecker;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.media.AudioAttributes;
import android.media.MediaPlayer;
import android.net.Uri;
import android.os.Build;
import android.os.PowerManager;
import android.provider.Settings;
import android.util.Log;
import android.webkit.JavascriptInterface;
import android.webkit.WebView;

import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.regex.Pattern;

/**
 * Brücke zwischen der Web-App und der Android-App (window.BilalNative): Handy-Daten speichern, Alarme planen,
 * Azan vorhören, Rechte prüfen, Moscheeseiten laden. Wird nur aus den eigenen Seiten benutzt
 * (Bündel in der App und Weboberfläche der Uhr).
 */
public class Bridge {
    private static final Pattern VOICE = Pattern.compile("[a-z0-9_]{1,32}");
    private final MainActivity act;
    private final WebView web;
    private MediaPlayer preview;

    Bridge(MainActivity act, WebView web) {
        this.act = act;
        this.web = web;
    }

    // ---------- Daten
    @JavascriptInterface
    public String getState(String key) {
        return act.getSharedPreferences("state", Activity.MODE_PRIVATE).getString(key, "");
    }

    @JavascriptInterface
    public void setState(String key, String value) {
        if (key == null || key.length() > 120 || (value != null && value.length() > 2_000_000)) return;
        android.content.SharedPreferences.Editor e = act.getSharedPreferences("state", Activity.MODE_PRIVATE).edit();
        if (value == null || value.isEmpty()) e.remove(key); else e.putString(key, value);
        e.apply();
    }

    @JavascriptInterface
    public void setSchedule(String json) {
        Schedule.save(act, json);
    }

    // ---------- Webseiten laden (CORS umgehen); nur Mawaqit
    @JavascriptInterface
    public void fetchText(final int id, final String url) {
        fetchAuth(id, url, null, null);
    }

    // Wie fetchText, mit einem zusätzlichen Kopffeld für die Mawaqit-Schnittstelle
    // (Authorization für die Anmeldung, Api-Access-Token für die Suche)
    @JavascriptInterface
    public void fetchAuth(final int id, final String url, final String header, final String value) {
        new Thread(() -> {
            String result;
            boolean ok = false;
            try {
                if (url == null || !url.startsWith("https://mawaqit.net/")) throw new SecurityException("Adresse nicht erlaubt");
                if (header != null && !("Authorization".equals(header) || "Api-Access-Token".equals(header))) throw new SecurityException("Kopffeld nicht erlaubt");
                HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
                c.setConnectTimeout(10000);
                c.setReadTimeout(20000);
                c.setRequestProperty("User-Agent", "Mozilla/5.0 (Bilal)");
                if (header != null && value != null) c.setRequestProperty(header, value);
                if (c.getResponseCode() != 200) throw new Exception("HTTP " + c.getResponseCode());
                try (InputStream in = c.getInputStream()) {
                    ByteArrayOutputStream out = new ByteArrayOutputStream();
                    byte[] buf = new byte[16384];
                    int n;
                    while ((n = in.read(buf)) > 0) {
                        out.write(buf, 0, n);
                        if (out.size() > 4_000_000) throw new Exception("zu groß");
                    }
                    result = out.toString("UTF-8");
                    ok = true;
                }
                c.disconnect();
            } catch (Exception e) {
                result = String.valueOf(e);
            }
            final String js = "window.__bilalCb(" + id + "," + ok + "," + JSONObject.quote(result) + ")";
            act.runOnUiThread(() -> web.evaluateJavascript(js, null));
        }).start();
    }

    // ---------- Azan vorhören
    @JavascriptInterface
    public void previewVoice(final String id, final boolean fajr) {
        if (id == null || !VOICE.matcher(id).matches()) return;
        act.runOnUiThread(() -> {
            stopPreview();
            String[] names = fajr ? new String[]{id + "_fajr.mp3", id + ".mp3"} : new String[]{id + ".mp3"};
            for (String n : names) {
                try {
                    MediaPlayer p = new MediaPlayer();
                    p.setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build());
                    if (!Voices.source(act, p, n)) { p.release(); continue; }
                    p.setOnCompletionListener(m -> stopPreview());
                    p.prepare();
                    p.start();
                    preview = p;
                    // Vorhören: nur die ersten 5 Sekunden
                    new android.os.Handler(android.os.Looper.getMainLooper()).postDelayed(() -> { if (preview == p) stopPreview(); }, 5000);
                    return;
                } catch (Exception e) {
                    Log.w("Bilal", "Vorhören " + n + ": " + e);
                }
            }
        });
    }

    // ---------- Stimme aus der Azan-Bibliothek aufs Handy laden (genau eine; ersetzt die vorige)
    // Antwort über window.__bilalCb(id, ok, text); Prüfsummen aus der Bibliotheksliste
    @JavascriptInterface
    public void downloadVoice(final int cb, final String id, final String shaN, final String shaF) {
        new Thread(() -> {
            boolean ok = false;
            String result = "";
            try {
                if (id == null || !VOICE.matcher(id).matches() || shaN == null || !shaN.matches("[0-9a-f]{64}")
                        || (shaF != null && !shaF.isEmpty() && !shaF.matches("[0-9a-f]{64}"))) throw new SecurityException("ungültig");
                Voices.download(act, id, shaN, shaF == null || shaF.isEmpty() ? null : shaF);
                ok = true;
                result = id;
            } catch (Exception e) {
                result = String.valueOf(e.getMessage());
            }
            final String js = "window.__bilalCb(" + cb + "," + ok + "," + JSONObject.quote(result) + ")";
            act.runOnUiThread(() -> web.evaluateJavascript(js, null));
        }).start();
    }

    @JavascriptInterface
    public int downloadProgress() { return Voices.progress; }

    @JavascriptInterface
    public String downloadedVoice() { return Voices.downloaded(act); }

    @JavascriptInterface
    public void stopPreview() {
        act.runOnUiThread(() -> {
            if (preview != null) {
                try { preview.stop(); } catch (Exception ignored) { }
                preview.release();
                preview = null;
            }
        });
    }

    // ---------- Rechte
    @JavascriptInterface
    public String permissions() {
        boolean notif = Build.VERSION.SDK_INT < 33 || act.checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) == PackageManager.PERMISSION_GRANTED;
        PowerManager pm = (PowerManager) act.getSystemService(Activity.POWER_SERVICE);
        boolean battery = pm.isIgnoringBatteryOptimizations(act.getPackageName());
        try {
            return new JSONObject().put("notifications", notif).put("exactAlarms", Schedule.canExact(act)).put("battery", battery).toString();
        } catch (Exception e) {
            return "{}";
        }
    }

    @JavascriptInterface
    public void requestPermission(final String kind) {
        act.runOnUiThread(() -> {
            try {
                if ("notifications".equals(kind)) {
                    if (Build.VERSION.SDK_INT >= 33) act.requestPermissions(new String[]{Manifest.permission.POST_NOTIFICATIONS}, 7);
                    else act.startActivity(new Intent(Settings.ACTION_APP_NOTIFICATION_SETTINGS).putExtra(Settings.EXTRA_APP_PACKAGE, act.getPackageName()));
                } else if ("exactAlarms".equals(kind)) {
                    if (Build.VERSION.SDK_INT >= 31)
                        act.startActivity(new Intent(Settings.ACTION_REQUEST_SCHEDULE_EXACT_ALARM, Uri.parse("package:" + act.getPackageName())));
                } else if ("battery".equals(kind)) {
                    act.startActivity(new Intent(Settings.ACTION_REQUEST_IGNORE_BATTERY_OPTIMIZATIONS, Uri.parse("package:" + act.getPackageName())));
                }
            } catch (Exception e) {
                Log.w("Bilal", "Recht " + kind + ": " + e);
                try { act.startActivity(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:" + act.getPackageName()))); } catch (Exception ignored) { }
            }
        });
    }

    // Widget auf den Startbildschirm legen lassen (Android fragt nach; nicht jeder Startbildschirm unterstützt das)
    @JavascriptInterface
    public boolean pinWidget(final String name) {
        final Class<?> cls;
        switch (name == null ? "" : name) {
            case "prayers": cls = PrayerWidget.class; break;
            case "next": cls = NextPrayerWidget.class; break;
            case "third": cls = LastThirdWidget.class; break;
            case "hijri": cls = HijriWidget.class; break;
            case "azan": cls = AzanWidget.class; break;
            case "dhikr": cls = DhikrWidget.class; break;
            default: return false;
        }
        if (Build.VERSION.SDK_INT < 26) return false;
        final android.appwidget.AppWidgetManager m = android.appwidget.AppWidgetManager.getInstance(act);
        if (!m.isRequestPinAppWidgetSupported()) return false;
        act.runOnUiThread(() -> m.requestPinAppWidget(new android.content.ComponentName(act, cls), null, null));
        return true;
    }

    // Benachrichtigungs-Einstellungen von Android für diese App (Töne, Kanäle ein- und ausschalten)
    @JavascriptInterface
    public void openNotificationSettings() {
        act.runOnUiThread(() -> {
            try {
                act.startActivity(new Intent(Settings.ACTION_APP_NOTIFICATION_SETTINGS).putExtra(Settings.EXTRA_APP_PACKAGE, act.getPackageName()));
            } catch (Exception e) {
                Log.w("Bilal", "Benachrichtigungs-Einstellungen: " + e);
            }
        });
    }

    // ---------- Uhr
    @JavascriptInterface
    public void findClock() {
        act.runOnUiThread(() -> act.findClock(true));
    }

    // Andere Uhr im WLAN wählen ("Uhr auswählen"): Adresse merken und ihre Oberfläche laden
    @JavascriptInterface
    public void useClock(String url) {
        if (url == null || !url.matches("http://(\\d{1,3}\\.){3}\\d{1,3}(:\\d+)?/?")) return;
        final String b = url.endsWith("/") ? url.substring(0, url.length() - 1) : url;
        act.runOnUiThread(() -> act.show(b));
    }

    @JavascriptInterface
    public boolean onClock() {
        return act.onClock();
    }
}
