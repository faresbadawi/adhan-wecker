package de.smartazan.wecker;

import android.content.Context;
import android.content.res.AssetFileDescriptor;
import android.media.MediaPlayer;
import android.util.Log;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.MessageDigest;

// Azan-Stimmen auf dem Handy: zwei liegen fest in der App (assets/azans), dazu genau eine aus der
// Azan-Bibliothek, die die App lädt und in files/azans ablegt (spielt auch ohne Internet).
final class Voices {
    static final String LIB = "https://faresbadawi.github.io/adhan-wecker/azans/";
    static volatile int progress = -1; // laufender Download in Prozent, -1 = keiner

    private Voices() { }

    static File dir(Context c) {
        File d = new File(c.getFilesDir(), "azans");
        if (!d.isDirectory()) d.mkdirs();
        return d;
    }

    // Kennung der geladenen Bibliotheks-Stimme ("" = keine)
    static String downloaded(Context c) {
        File[] fs = dir(c).listFiles();
        if (fs == null) return "";
        for (File f : fs) {
            String n = f.getName();
            if (n.endsWith(".mp3") && !n.endsWith("_fajr.mp3")) return n.substring(0, n.length() - 4);
        }
        return "";
    }

    // Datei in den Player: zuerst die geladene Stimme, dann die in der App; false = gibt es nicht
    static boolean source(Context c, MediaPlayer p, String name) {
        if (name == null || !name.matches("[a-z0-9_]{1,40}\\.mp3")) return false;
        File f = new File(dir(c), name);
        try {
            if (f.isFile() && f.length() > 0) {
                p.setDataSource(f.getAbsolutePath());
                return true;
            }
            try (AssetFileDescriptor afd = c.getAssets().openFd("azans/" + name)) {
                p.setDataSource(afd.getFileDescriptor(), afd.getStartOffset(), afd.getLength());
                return true;
            }
        } catch (Exception e) {
            Log.w("Bilal", "Azan " + name + ": " + e);
            return false;
        }
    }

    // Lädt <id>.mp3 (und <id>_fajr.mp3) aus der Bibliothek, prüft die Prüfsummen aus der Liste und ersetzt
    // danach die bisher geladene Stimme. Wirft bei jedem Fehler; dann bleibt die alte Stimme erhalten.
    static void download(Context c, String id, String shaN, String shaF) throws Exception {
        File d = dir(c);
        progress = 0;
        try {
            File n = fetch(id + ".mp3", shaN, new File(d, id + ".mp3.new"), 0, shaF != null ? 70 : 100);
            File f = shaF != null ? fetch(id + "_fajr.mp3", shaF, new File(d, id + "_fajr.mp3.new"), 70, 100) : null;
            File[] old = d.listFiles();
            if (old != null) for (File o : old) if (!o.getName().endsWith(".new")) o.delete();
            if (!n.renameTo(new File(d, id + ".mp3"))) throw new Exception("Speichern fehlgeschlagen");
            if (f != null && !f.renameTo(new File(d, id + "_fajr.mp3"))) throw new Exception("Speichern fehlgeschlagen");
        } finally {
            File[] rest = d.listFiles();
            if (rest != null) for (File o : rest) if (o.getName().endsWith(".new")) o.delete();
            progress = -1;
        }
    }

    private static File fetch(String name, String sha, File out, int from, int to) throws Exception {
        HttpURLConnection con = (HttpURLConnection) new URL(LIB + name).openConnection();
        con.setConnectTimeout(15000);
        con.setReadTimeout(30000);
        if (con.getResponseCode() != 200) throw new Exception("HTTP " + con.getResponseCode());
        long total = con.getContentLengthLong();
        MessageDigest md = MessageDigest.getInstance("SHA-256");
        long done = 0;
        try (InputStream in = con.getInputStream(); FileOutputStream o = new FileOutputStream(out)) {
            byte[] buf = new byte[16384];
            int r;
            while ((r = in.read(buf)) > 0) {
                o.write(buf, 0, r);
                md.update(buf, 0, r);
                done += r;
                if (done > 15_000_000) throw new Exception("zu groß");
                if (total > 0) progress = from + (int) ((to - from) * done / total);
            }
        } finally {
            con.disconnect();
        }
        StringBuilder hex = new StringBuilder();
        for (byte b : md.digest()) hex.append(String.format("%02x", b));
        if (!hex.toString().equalsIgnoreCase(sha)) throw new Exception("Prüfsumme falsch");
        return out;
    }
}
