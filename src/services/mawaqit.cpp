#include "mawaqit.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "http_util.h"
#include "net_lock.h"
#include <mbedtls/base64.h>

namespace mawaqit
{
    // HTTPS-Abruf in body (landet bei Bedarf im PSRAM)
    static bool get(const String &url, String &body)
    {
        netlock::Guard net; // nicht gleichzeitig mit anderen Abrufen
        WiFiClientSecure client;
        client.setInsecure(); // öffentliche Daten, kein Zertifikat hinterlegt
        HTTPClient http;
        http.useHTTP10(true);
        http.setTimeout(15000);
        http.setUserAgent("Mozilla/5.0 (Bilal)");
        if (!http.begin(client, url))
            return false;
        const int code = http.GET();
        if (code != 200)
        {
            Serial.printf("Mawaqit: HTTP %d fuer %s\n", code, url.c_str());
            http.end();
            return false;
        }
        const bool ok = httputil::readBody(http, body);
        http.end();
        return ok;
    }

    // HTTPS-Abruf der Mawaqit-Schnittstelle mit Anmeldung (Basic) oder Zugangsschlüssel
    static bool apiGet(const String &url, const char *user, const char *pass, const char *token, String &body, int &code)
    {
        netlock::Guard net;
        WiFiClientSecure client;
        client.setInsecure();
        HTTPClient http;
        http.useHTTP10(true);
        http.setTimeout(15000);
        http.setUserAgent("Mozilla/5.0 (Bilal)");
        code = 0;
        if (!http.begin(client, url))
            return false;
        if (user)
            http.setAuthorization(user, pass);
        if (token)
            http.addHeader("Api-Access-Token", token);
        http.addHeader("Accept", "application/json");
        code = http.GET();
        if (code != 200)
        {
            Serial.printf("Mawaqit-API: HTTP %d\n", code);
            http.end();
            if (code < 0)
                code = 0;
            return false;
        }
        const bool ok = httputil::readBody(http, body);
        http.end();
        return ok;
    }

    static String urlEncode(const char *s)
    {
        String out;
        for (; *s; s++)
        {
            const uint8_t c = *s;
            if (isalnum(c) || c == '-' || c == '_' || c == '.')
                out += (char)c;
            else
            {
                char buf[4];
                snprintf(buf, sizeof(buf), "%%%02X", c);
                out += buf;
            }
        }
        return out;
    }

    // ---------- Öffentliche Moscheeseite
    // Die Daten der Seite (u. a. der Jahreskalender) stehen Base64-kodiert in <script id="screen-payload">:
    // 16 Bytes Zufall, danach JSON, jedes Byte mit dem Zufall und einem festen Schlüssel aus Mawaqits Skript verknüpft.
    static const char *const KEY0 = "k3Yq9vT2mW8xR4pL7nB1cZ6hJ0sD5fGa";
    static String s_key; // zuletzt passender Schlüssel (leer = KEY0)

    static bool xorDecode(const uint8_t *b, size_t n, const String &key, String &out)
    {
        if (n <= 16 || key.length() != 32)
            return false;
        char *buf = (char *)malloc(n - 16 + 1);
        if (!buf)
            return false;
        for (size_t i = 16; i < n; i++)
            buf[i - 16] = b[i] ^ b[(i - 16) % 16] ^ key[(i - 16) % 32];
        buf[n - 16] = 0;
        out = String();
        out.concat(buf, n - 16);
        free(buf);
        int j = 0;
        while (j < (int)out.length() && isspace((uint8_t)out[j]))
            j++;
        return j < (int)out.length() && out[j] == '{' && out.indexOf("\"calendar\"") >= 0;
    }

    // Neuer Schlüssel, falls Mawaqit ihn tauscht: steht im Skript der Seite vor getElementById("screen-payload")
    static String findKey(const String &html)
    {
        for (int p = html.indexOf("src=\"/build/"); p >= 0; p = html.indexOf("src=\"/build/", p + 1))
        {
            const int s = p + 5, e = html.indexOf('"', s);
            if (e < 0)
                break;
            String js;
            if (!get("https://mawaqit.net" + html.substring(s, e), js))
                continue;
            const int q = js.indexOf("screen-payload");
            for (int i = q - 1; q > 0 && i >= 33 && i > q - 800; i--)
            {
                if (js[i] != '"' || js[i - 33] != '"')
                    continue;
                bool ok = true;
                for (int k = i - 32; k < i && ok; k++)
                    ok = isalnum((uint8_t)js[k]);
                if (ok)
                    return js.substring(i - 32, i);
            }
        }
        return String();
    }

    // JSON-Daten der Moscheeseite entschlüsseln
    static bool payload(const String &html, String &json)
    {
        int p = html.indexOf("id=\"screen-payload\"");
        p = p >= 0 ? html.indexOf('>', p) : -1;
        const int e = p >= 0 ? html.indexOf("</script>", p) : -1;
        if (e < 0)
            return false;
        String b64 = html.substring(p + 1, e);
        b64.trim();
        const size_t cap = b64.length() * 3 / 4 + 4;
        uint8_t *buf = (uint8_t *)malloc(cap);
        if (!buf)
            return false;
        size_t n = 0;
        bool ok = mbedtls_base64_decode(buf, cap, &n, (const uint8_t *)b64.c_str(), b64.length()) == 0;
        b64 = String();
        if (ok)
        {
            ok = xorDecode(buf, n, s_key.length() ? s_key : String(KEY0), json);
            if (!ok)
            {
                const String k = findKey(html);
                ok = k.length() == 32 && xorDecode(buf, n, k, json);
                if (ok)
                    s_key = k;
            }
        }
        free(buf);
        return ok;
    }

    // Text zwischen a und dem Zeichen end
    static String between(const String &h, const char *a, char end)
    {
        int p = h.indexOf(a);
        if (p < 0)
            return String();
        p += strlen(a);
        const int e = h.indexOf(end, p);
        return e < 0 ? String() : h.substring(p, e);
    }

    // ---------- Offizielle Schnittstelle (Konto des Nutzers): ganzes Jahr mit Angaben zur Moschee
    static bool apiTimes(const char *uuid, const char *token, String &body)
    {
        int code = 0;
        return uuid && uuid[0] && token && token[0] &&
               apiGet("https://mawaqit.net/api/2.0/mosque/" + urlEncode(uuid) + "/prayer-times", nullptr, nullptr, token,
                      body, code);
    }

    static int parseHHMM(const char *s)
    {
        if (!s || strlen(s) < 5 || s[2] != ':')
            return -1;
        return atoi(s) * 60 + atoi(s + 3);
    }

    // calendar[Monat]["Tag"] = [Fajr, Shuruq, Dhuhr, Asr, Maghrib, Isha] aus JSON lesen
    static bool readCalendar(const String &json, int month, uint16_t minutes[31][6], int &days)
    {
        JsonDocument filter;
        filter["calendar"] = true;
        JsonDocument doc;
        const DeserializationError err = deserializeJson(doc, json, DeserializationOption::Filter(filter));
        if (err)
        {
            Serial.printf("Mawaqit: JSON-Fehler %s\n", err.c_str());
            return false;
        }
        JsonObject cal = doc["calendar"][month - 1];
        if (cal.isNull())
            return false;
        days = 0;
        for (JsonPair day : cal)
        {
            const int d = atoi(day.key().c_str());
            JsonArray t = day.value();
            const int n = t.size();
            if (d < 1 || d > 31 || n < 6)
                return false;
            // Meist 6 Zeiten [Fajr, Shuruq, Dhuhr, Asr, Maghrib, Isha]; manche Moscheen (z. B. Türkei) haben 7 mit einer
            // zusätzlichen Zeit nach Fajr. Deshalb: Fajr = erste, Sonnenaufgang und die vier Gebete = die letzten fünf.
            const int idx[6] = {0, n - 5, n - 4, n - 3, n - 2, n - 1};
            for (int p = 0; p < 6; p++)
            {
                const int m = parseHHMM(t[idx[p]]);
                if (m < 0)
                    return false;
                minutes[d - 1][p] = m;
            }
            days = max(days, d);
        }
        return days >= 28;
    }

    bool fetchMonth(const char *slug, const char *uuid, const char *token, int month, uint16_t minutes[31][6], int &days)
    {
        if (month < 1 || month > 12)
            return false;
        String body;
        if (apiTimes(uuid, token, body))
        {
            if (readCalendar(body, month, minutes, days))
                return true;
            Serial.println("Mawaqit-API: kein Kalender, versuche die Seite");
        }
        body = String();
        if (!slug || !slug[0])
            return false;
        String html, json;
        if (!get("https://mawaqit.net/de/" + urlEncode(slug), html))
            return false;
        const bool ok = payload(html, json);
        html = String(); // Speicher früh freigeben
        if (!ok)
        {
            Serial.println("Mawaqit: Kalender auf der Moscheeseite nicht gefunden");
            return false;
        }
        return readCalendar(json, month, minutes, days);
    }

    bool resolve(const char *slug, const char *id, const char *uuid, const char *token, Info &out)
    {
        // 1. Mit Konto: offizielle Schnittstelle
        String body;
        if (apiTimes(uuid, token, body) && body.indexOf("\"calendar\"") >= 0)
        {
            JsonDocument filter;
            filter["name"] = filter["label"] = filter["countryCode"] = filter["timezone"] = true;
            filter["latitude"] = filter["longitude"] = filter["url"] = true;
            JsonDocument doc;
            if (!deserializeJson(doc, body, DeserializationOption::Filter(filter)))
            {
                const String url = doc["url"] | "";
                const String tail = url.substring(url.lastIndexOf('/') + 1);
                out.slug = tail.length() && tail != "id" ? tail : String(slug ? slug : "");
                out.uuid = uuid;
                out.name = doc["name"] | (doc["label"] | "");
                out.country = doc["countryCode"] | "";
                out.timezone = doc["timezone"] | "";
                out.latitude = doc["latitude"] | 0.0f;
                out.longitude = doc["longitude"] | 0.0f;
                out.name.trim();
                if (!out.name.length())
                    out.name = out.slug;
                if (out.slug.length())
                    return true;
            }
        }
        body = String();

        // 2. Ohne Konto: öffentliche Seite
        String url = "https://mawaqit.net/de/";
        if (id && id[0])
            url += "id/" + urlEncode(id);
        else if (slug && slug[0])
            url += urlEncode(slug);
        else
            return false;
        String html;
        if (!get(url, html))
            return false;

        // Kennung aus <link rel="canonical" href="https://mawaqit.net/xx/<slug>"> (der App-Link enthält nur eine Nummer)
        out.slug = slug && slug[0] ? String(slug) : String();
        const int c = html.indexOf("rel=\"canonical\"");
        if (c >= 0)
        {
            const int h = html.indexOf("href=\"", c);
            const int e = h >= 0 ? html.indexOf('"', h + 6) : -1;
            if (h >= 0 && e > h)
            {
                const String href = html.substring(h + 6, e);
                const String tail = href.substring(href.lastIndexOf('/') + 1);
                if (tail.length() && tail != "id")
                    out.slug = tail;
            }
        }
        String json;
        if (!out.slug.length() || !payload(html, json)) // ohne Kalender keine brauchbare Moschee
            return false;
        json = String();
        // Name aus der Überschrift (voller Name, z. B. "DMK e.V - Braunschweig"), sonst aus og:title
        const int a = html.indexOf("<h1>"), z = a >= 0 ? html.indexOf("</h1>", a) : -1;
        out.name = String();
        for (int i = a + 4, tag = 0; a >= 0 && z > a && i < z; i++)
        {
            const char ch = html[i];
            if (ch == '<')
                tag = 1;
            else if (ch == '>')
                tag = 0;
            else if (!tag && !(ch == '\n' || ch == '\r' || (ch == ' ' && out.name.endsWith(" "))))
                out.name += ch;
        }
        out.name.trim();
        if (!out.name.length())
            out.name = between(html, "property=\"og:title\" content=\"", '"');
        out.name.replace("&quot;", "\"");
        out.name.replace("&#039;", "'");
        out.name.replace("&#39;", "'");
        out.name.replace("&lt;", "<");
        out.name.replace("&gt;", ">");
        out.name.replace("&amp;", "&");
        out.name.trim();
        out.latitude = between(html, "let latitude = ", ';').toFloat();
        out.longitude = between(html, "let longitude = ", ';').toFloat();
        const String locale = between(html, "let locale = '", '\''); // z. B. "de-FR"
        out.country = locale.length() > 3 ? locale.substring(locale.lastIndexOf('-') + 1) : String();
        const String u = between(html, "/api/2.0/mosque/", '/');
        out.uuid = u.length() == 36 ? u : String(uuid ? uuid : "");
        out.timezone = String();
        if (!out.name.length())
            out.name = out.slug;
        return true;
    }

    bool login(const char *user, const char *pass, String &token, int &code)
    {
        String body;
        if (!user || !user[0] || !pass || !pass[0])
            return false;
        if (!apiGet("https://mawaqit.net/api/2.0/me", user, pass, nullptr, body, code))
            return false;
        JsonDocument filter;
        filter["apiAccessToken"] = true;
        JsonDocument doc;
        if (deserializeJson(doc, body, DeserializationOption::Filter(filter)))
            return false;
        token = doc["apiAccessToken"] | "";
        return token.length() > 0;
    }

    bool search(const char *token, const char *word, float lat, float lon, bool byPlace, String &body, int &code)
    {
        if (!token || !token[0])
            return false;
        String url = "https://mawaqit.net/api/2.0/mosque/search?";
        if (byPlace)
            url += "lat=" + String(lat, 5) + "&lon=" + String(lon, 5);
        else
            url += "word=" + urlEncode(word ? word : "");
        return apiGet(url, nullptr, nullptr, token, body, code);
    }
}
