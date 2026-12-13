#include "prayer_screen.h"
#include "config.h"
#include "theme.h"
#include "ui.h"

extern "C"
{
    extern const lv_img_dsc_t *const img_wifi_list[2];
    LV_IMG_DECLARE(img_alarm);
    LV_IMG_DECLARE(img_sunrise);
}

namespace prayer_screen
{
    using namespace theme;

    static constexpr int CELLS = sizeof(model::DAILY_PRAYERS) / sizeof(model::DAILY_PRAYERS[0]);
    static constexpr lv_coord_t CELL_W = 86, CELL_H = 64, ROW_Y = 238;

    static lv_obj_t *s_clock, *s_date, *s_holiday;
    static int s_lastNext = -1;
    static lv_obj_t *s_content, *s_loading;
    static lv_obj_t *s_nextName, *s_countdown;
    static lv_obj_t *s_cell[CELLS], *s_cellTime[CELLS], *s_cellName[CELLS];
    static lv_obj_t *s_wifi;
    static lv_obj_t *s_azan, *s_azanName, *s_azanTitle, *s_azanVoice;
    static lv_obj_t *s_sunrise, *s_nextLbl;
    static void (*s_onAzanTap)() = nullptr;
    static lv_obj_t *s_wxIcon, *s_wxTemp, *s_city;
    static lv_obj_t *s_wifiIcon;
    static lv_obj_t *s_alarmRow, *s_alarmTime;
    static lv_obj_t *s_hijriRow, *s_hDay, *s_hMonth, *s_hYear; // Hijri-Datum unter dem Datum
    static lv_obj_t *s_sunRow, *s_sunTime;                    // Shuruq (Sonnenaufgang) links neben "Nächstes Gebet"
    static void createWifiOverlay(lv_obj_t *scr)
    {
        s_wifi = box(scr);
        lv_obj_set_size(s_wifi, SCREEN_W, SCREEN_H);
        surface(s_wifi);
        lv_obj_set_style_bg_opa(s_wifi, LV_OPA_COVER, 0);
        lv_obj_add_flag(s_wifi, LV_OBJ_FLAG_HIDDEN);

        lv_obj_t *card = box(s_wifi);
        lv_obj_set_size(card, 456, 230);
        lv_obj_align(card, LV_ALIGN_CENTER, 0, -22); // darunter die Sprachwahl
        lv_obj_set_style_radius(card, 14, 0);
        setRole(card, Role::ACCENT);
        surface(card);
        lv_obj_set_style_border_opa(card, LV_OPA_60, 0);
        lv_obj_set_style_border_width(card, 2, 0);

        lv_obj_align(image(card, lang::text(TXT_WIFI_TITLE), Role::ACCENT), LV_ALIGN_TOP_MID, 0, 16);
        divider(card, 200, 66, 150);
        // an der Anfangsseite der Sprache ausgerichtet (Arabisch rechts)
        alignStart(image(card, lang::text(TXT_WIFI_1), Role::MAIN), 24, 86);
        lv_obj_t *step2 = image(card, lang::text(TXT_WIFI_2), Role::MAIN);
        alignStart(step2, 24, 128);
        // IP in lateinischer Schrift, sonst setzt Amiri arabische Trennzeichen
        lv_obj_t *ip = label(card, &font_josefin_20, Role::MAIN, "192.168.4.1");
        if (lang::rtl())
            lv_obj_align_to(ip, step2, LV_ALIGN_OUT_LEFT_MID, -8, 2);
        else
            lv_obj_align_to(ip, step2, LV_ALIGN_OUT_RIGHT_MID, 8, 0);
        alignStart(image(card, lang::text(TXT_WIFI_3), Role::MAIN), 24, 170);

        // QR-Code zum Verbinden mit dem offenen WLAN der Uhr; danach öffnet das Handy die Einrichtungsseite selbst.
        // Auf der Endseite der Leserichtung (Arabisch links), weißer Rand als Ruhezone für die Kamera
        lv_obj_t *qrBox = lv_obj_create(card);
        lv_obj_remove_style_all(qrBox);
        lv_obj_set_size(qrBox, 112, 112);
        lv_obj_set_style_bg_color(qrBox, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(qrBox, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(qrBox, 8, 0);
        lv_obj_clear_flag(qrBox, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_align(qrBox, lang::rtl() ? LV_ALIGN_TOP_LEFT : LV_ALIGN_TOP_RIGHT, lang::rtl() ? 18 : -18, 78);
        lv_obj_t *qr = lv_qrcode_create(qrBox, 100, lv_color_black(), lv_color_white());
        static const char WIFI_QR[] = "WIFI:T:nopass;S:" SETUP_AP_NAME ";;";
        lv_qrcode_update(qr, WIFI_QR, strlen(WIFI_QR));
        lv_obj_center(qr);
        lv_obj_t *scan = image(card, lang::text(TXT_WIFI_SCAN), Role::ACCENT);
        lv_obj_align_to(scan, qrBox, LV_ALIGN_OUT_BOTTOM_MID, 0, 8);

        // Sprachwahl: jede Sprache in ihrer eigenen Schrift; Antippen speichert sie und startet die Uhr neu
        // (die Texte stehen als Bilder je Sprache bereit und werden beim Start gewählt)
        static const char *const CODES[] = {"ar", "de", "en"};
        for (int i = 0; i < 3; i++)
        {
            lv_obj_t *b = box(s_wifi);
            lv_obj_set_size(b, 120, 38);
            lv_obj_align(b, LV_ALIGN_BOTTOM_MID, (i - 1) * 132, -10);
            lv_obj_set_style_radius(b, 19, 0);
            const bool cur = (int)lang::get() == i;
            setRole(b, cur ? Role::ACCENT : Role::MUTED);
            surface(b);
            lv_obj_set_style_border_width(b, cur ? 2 : 1, 0);
            lv_obj_set_style_border_opa(b, cur ? LV_OPA_80 : LV_OPA_40, 0);
            lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_center(image(b, ui_texts[i][TXT_LANG_SELF], cur ? Role::ACCENT : Role::MAIN));
            lv_obj_add_event_cb(b, [](lv_event_t *e) {
                const char *code = (const char *)lv_event_get_user_data(e);
                if (strcmp(code, lang::code()) == 0 || !lang::save(code))
                    return;
                lv_timer_create([](lv_timer_t *) { ESP.restart(); }, 300, nullptr);
            }, LV_EVENT_CLICKED, (void *)CODES[i]);
        }
    }

    // Vollflächig und klickbar: ein Tippen irgendwo beendet den Azan
    static void createAzanOverlay(lv_obj_t *scr)
    {
        s_azan = box(scr);
        lv_obj_add_flag(s_azan, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(s_azan, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_size(s_azan, SCREEN_W, SCREEN_H);
        lv_obj_add_event_cb(s_azan, [](lv_event_t *) { if (s_onAzanTap) s_onAzanTap(); }, LV_EVENT_CLICKED, nullptr);
        background(s_azan);

        lv_obj_t *card = box(s_azan);
        lv_obj_set_size(card, 380, 220);
        lv_obj_center(card);
        lv_obj_set_style_radius(card, 14, 0);
        setRole(card, Role::ACCENT);
        surface(card);
        lv_obj_set_style_bg_opa(card, LV_OPA_70, 0);
        lv_obj_set_style_border_opa(card, LV_OPA_70, 0);
        lv_obj_set_style_border_width(card, 2, 0);

        s_azanTitle = image(card, lang::text(TXT_AZAN_NOW), Role::MAIN);
        lv_obj_align(s_azanTitle, LV_ALIGN_TOP_MID, 0, 26);
        // Hörprobe: Name des Muezzins (kommt aus der App, auch arabisch) anstelle des Titels
        s_azanVoice = label(card, &font_josefin_20, Role::MAIN, "");
        lv_obj_set_width(s_azanVoice, 350);
        lv_label_set_long_mode(s_azanVoice, LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_align(s_azanVoice, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_base_dir(s_azanVoice, LV_BASE_DIR_AUTO, 0);
        lv_obj_align(s_azanVoice, LV_ALIGN_TOP_MID, 0, 28);
        lv_obj_add_flag(s_azanVoice, LV_OBJ_FLAG_HIDDEN);
        s_azanName = image(card, nullptr, Role::ACCENT);
        lv_obj_align(s_azanName, LV_ALIGN_TOP_MID, 0, 72);
        divider(card, 190, 140, 140);
        lv_obj_align(image(card, lang::text(TXT_AZAN_STOP), Role::MUTED), LV_ALIGN_TOP_MID, 0, 160);
    }

    // Hinweis nach dem Sonnenaufgang; Tippen schließt ihn
    static void createSunriseOverlay(lv_obj_t *scr)
    {
        s_sunrise = box(scr);
        lv_obj_add_flag(s_sunrise, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(s_sunrise, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_size(s_sunrise, SCREEN_W, SCREEN_H);
        lv_obj_add_event_cb(s_sunrise, [](lv_event_t *) { showSunrise(false); }, LV_EVENT_CLICKED, nullptr);
        background(s_sunrise);

        lv_obj_t *card = box(s_sunrise);
        lv_obj_set_size(card, 420, 200);
        lv_obj_center(card);
        lv_obj_set_style_radius(card, 14, 0);
        setRole(card, Role::ACCENT);
        surface(card);
        lv_obj_set_style_bg_opa(card, LV_OPA_70, 0);
        lv_obj_set_style_border_opa(card, LV_OPA_70, 0);
        lv_obj_set_style_border_width(card, 2, 0);

        lv_obj_align(image(card, lang::text(TXT_SUNRISE_TITLE), Role::MAIN), LV_ALIGN_TOP_MID, 0, 28);
        lv_obj_align(image(card, lang::text(TXT_SUNRISE_SUB), Role::ACCENT), LV_ALIGN_TOP_MID, 0, 80);
        divider(card, 210, 128, 150);
        lv_obj_align(image(card, lang::text(TXT_SUNRISE_HINT), Role::MUTED), LV_ALIGN_TOP_MID, 0, 150);
    }

    void create(lv_obj_t *scr, const char *city)
    {

        // Oben links: Uhr und Datum
        s_clock = label(scr, &font_clock_64, Role::MAIN, "--:--");
        lv_obj_set_pos(s_clock, MARGIN, 14);
        s_date = label(scr, &font_josefin_17, Role::MAIN, ""); // Datum heller als die Nebenschrift
        lv_obj_set_pos(s_date, MARGIN + 2, 67);

        // Hijri-Datum in Gold direkt darunter, in Leserichtung der Sprache
        s_hijriRow = box(scr);
        lv_obj_set_size(s_hijriRow, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_set_style_base_dir(s_hijriRow, lang::rtl() ? LV_BASE_DIR_RTL : LV_BASE_DIR_LTR, 0);
        lv_obj_set_flex_flow(s_hijriRow, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(s_hijriRow, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(s_hijriRow, 5, 0);
        lv_obj_set_pos(s_hijriRow, MARGIN + 2, 83);
        s_hDay = label(s_hijriRow, &font_josefin_17, Role::ACCENT, "");
        s_hMonth = image(s_hijriRow, nullptr, Role::ACCENT);
        s_hYear = label(s_hijriRow, &font_josefin_17, Role::ACCENT, "");
        lv_obj_add_flag(s_hijriRow, LV_OBJ_FLAG_HIDDEN);
        s_holiday = image(scr, nullptr, Role::ACCENT); // besonderer Tag statt Datum
        lv_obj_add_flag(s_holiday, LV_OBJ_FLAG_HIDDEN);

        // WLAN-Symbol oben neben der Uhr; Antippen führt zur Einstellungsseite (QR-Code, Netzwerk)
        lv_obj_t *hit = box(scr);
        lv_obj_add_flag(hit, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_pos(hit, 196, 14);
        lv_obj_set_size(hit, 44, 40);
        lv_obj_add_event_cb(hit, [](lv_event_t *) { ui::showPage(ui::PAGE_SETTINGS); }, LV_EVENT_CLICKED, nullptr);
        s_wifiIcon = image(hit, img_wifi_list[0], Role::ACCENT);
        lv_obj_align(s_wifiIcon, LV_ALIGN_TOP_LEFT, 4, 4);

        // Nächster Wecker (nur sichtbar, wenn einer aktiv ist)
        s_alarmRow = box(scr);
        lv_obj_set_size(s_alarmRow, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(s_alarmRow, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(s_alarmRow, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(s_alarmRow, 4, 0);
        lv_obj_set_pos(s_alarmRow, 196 + 8, 50);
        image(s_alarmRow, &img_alarm, Role::ACCENT);
        s_alarmTime = label(s_alarmRow, &font_josefin_17, Role::MUTED, "");
        lv_obj_add_flag(s_alarmRow, LV_OBJ_FLAG_HIDDEN);

        // Oben rechts: Titel und Stadt
        lv_obj_t *title = image(scr, lang::text(TXT_TITLE), Role::ACCENT);
        lv_obj_align(title, LV_ALIGN_TOP_RIGHT, -MARGIN, 20);

        // Oben rechts unter dem Titel: Wetter klein (Temperatur + Symbol), darunter der Ort
        lv_obj_t *wx = box(scr);
        lv_obj_set_size(wx, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(wx, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(wx, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(wx, 8, 0);
        lv_obj_align(wx, LV_ALIGN_TOP_RIGHT, -MARGIN, 52);
        s_wxTemp = label(wx, &font_temp_30, Role::MAIN, "");
        s_wxIcon = image(wx, nullptr, Role::ACCENT);

        // Ort klein unter dem Wetter, auf Höhe des Datums links (verdeckt nicht mehr die Weckzeit).
        // Festes Feld, rechtsbündig; Schreibrichtung aus dem Namen (lateinisch oder arabisch).
        s_city = label(scr, &font_josefin_17, Role::MUTED, city);
        lv_obj_set_width(s_city, 210);
        lv_label_set_long_mode(s_city, LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_align(s_city, LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_style_base_dir(s_city, LV_BASE_DIR_AUTO, 0);
        lv_obj_align(s_city, LV_ALIGN_TOP_RIGHT, -MARGIN, 82);

        divider(scr, SCREEN_W / 2, 113, SCREEN_W / 2 - MARGIN); // etwas tiefer: Platz für das Hijri-Datum

        s_loading = image(scr, lang::text(TXT_LOADING), Role::MUTED);
        lv_obj_align(s_loading, LV_ALIGN_TOP_MID, 0, 170);

        // Inhalt, erst sichtbar wenn Zeiten vorliegen
        s_content = box(scr);
        lv_obj_set_size(s_content, SCREEN_W, SCREEN_H);
        lv_obj_add_flag(s_content, LV_OBJ_FLAG_HIDDEN);

        // Shuruq links neben "Nächstes Gebet": Sonnenaufgangs-Symbol und Uhrzeit. Ohne Namen: „Sonnenaufgang“
        // ragte auf Deutsch und Englisch in „Nächstes Gebet“ hinein
        s_sunRow = box(s_content);
        lv_obj_set_size(s_sunRow, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_set_style_base_dir(s_sunRow, lang::rtl() ? LV_BASE_DIR_RTL : LV_BASE_DIR_LTR, 0);
        lv_obj_set_flex_flow(s_sunRow, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(s_sunRow, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(s_sunRow, 5, 0);
        lv_obj_set_pos(s_sunRow, MARGIN + 2, 125);
        image(s_sunRow, &img_sunrise, Role::ACCENT);
        s_sunTime = label(s_sunRow, &font_josefin_17, Role::MAIN, "--:--");
        lv_obj_set_style_base_dir(s_sunTime, LV_BASE_DIR_LTR, 0); // Uhrzeit immer 07:46, auch auf Arabisch

        s_nextLbl = image(s_content, lang::text(TXT_NEXT), Role::MUTED);
        lv_obj_align(s_nextLbl, LV_ALIGN_TOP_MID, 0, 121);
        s_nextName = image(s_content, nullptr, Role::ACCENT);
        lv_obj_align(s_nextName, LV_ALIGN_TOP_MID, 0, 140);
        s_countdown = label(s_content, &font_count_52, Role::MAIN, "--:--:--");
        lv_obj_align(s_countdown, LV_ALIGN_TOP_MID, 0, 180);

        // Fünf Gebete in Leserichtung: الفجر auf Arabisch ganz rechts, sonst Fajr ganz links
        const lv_coord_t x0 = (SCREEN_W - CELLS * CELL_W) / 2;
        for (int i = 0; i < CELLS; i++)
        {
            const model::Prayer p = model::DAILY_PRAYERS[i];
            lv_obj_t *c = box(s_content);
            lv_obj_set_pos(c, x0 + (lang::rtl() ? CELLS - 1 - i : i) * CELL_W + 3, ROW_Y);
            lv_obj_set_size(c, CELL_W - 6, CELL_H);
            lv_obj_set_style_radius(c, 10, 0);
            setRole(c, Role::ACCENT); // Rahmen und Hinterlegung
            lv_obj_set_style_border_opa(c, LV_OPA_COVER, 0);
            s_cell[i] = c;

            s_cellName[i] = image(c, prayerName(p, false), Role::ACCENT);
            lv_obj_align(s_cellName[i], LV_ALIGN_TOP_MID, 0, 6);
            s_cellTime[i] = label(c, &font_josefin_25, Role::MAIN, "--:--");
            lv_obj_align(s_cellTime[i], LV_ALIGN_TOP_MID, 0, 32);
        }

        // Overlays über allen Seiten
        createWifiOverlay(lv_layer_top());
        createSunriseOverlay(lv_layer_top());
        createAzanOverlay(lv_layer_top()); // ganz oben
    }

    void setClock(const struct tm &t)
    {
        static int lastMin = -1, lastDay = -1;
        if (t.tm_min != lastMin)
        {
            lastMin = t.tm_min;
            lv_label_set_text_fmt(s_clock, "%02d:%02d", t.tm_hour, t.tm_min);
        }
        if (t.tm_mday != lastDay)
        {
            lastDay = t.tm_mday;
            lv_label_set_text_fmt(s_date, "%02d.%02d.%04d", t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
        }
    }

    void setPrayers(const model::PrayerDay &day)
    {
        if (!day.valid)
        {
            lv_obj_add_flag(s_content, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(s_loading, LV_OBJ_FLAG_HIDDEN);
            return;
        }
        s_lastNext = -1; // Namen neu setzen (Freitag: Jumu'a)
        for (int i = 0; i < CELLS; i++)
        {
            lv_img_set_src(s_cellName[i], prayerName(model::DAILY_PRAYERS[i], false));
            lv_obj_align(s_cellName[i], LV_ALIGN_TOP_MID, 0, 6);
            const uint16_t m = day.minutes[model::DAILY_PRAYERS[i]];
            lv_label_set_text_fmt(s_cellTime[i], "%02d:%02d", m / 60, m % 60);
        }
        const uint16_t sr = day.minutes[model::SUNRISE];
        lv_label_set_text_fmt(s_sunTime, "%02d:%02d", sr / 60, sr % 60);
        if (day.hijriMonth >= 1 && day.hijriMonth <= 12)
        {
            lv_label_set_text_fmt(s_hDay, "%d", day.hijriDay);
            lv_img_set_src(s_hMonth, hijriMonthSmall(day.hijriMonth));
            lv_label_set_text_fmt(s_hYear, "%d", day.hijriYear);
            lv_obj_clear_flag(s_hijriRow, LV_OBJ_FLAG_HIDDEN);
        }
        lv_obj_add_flag(s_loading, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(s_content, LV_OBJ_FLAG_HIDDEN);
    }

    void setNext(model::Prayer p, int32_t secondsLeft)
    {
        if (p != s_lastNext)
        {
            s_lastNext = p;
            lv_img_set_src(s_nextName, prayerName(p, true));
            lv_obj_align(s_nextName, LV_ALIGN_TOP_MID, 0, 140);
            // Nach dem Fajr-Azan zählt die Uhr bis zum Sonnenaufgang (Ende der Fajr-Zeit)
            lv_img_set_src(s_nextLbl, lang::text(p == model::SUNRISE ? TXT_FAJR_ENDS : TXT_NEXT));
            lv_obj_align(s_nextLbl, LV_ALIGN_TOP_MID, 0, 121);
            for (int i = 0; i < CELLS; i++)
            {
                const bool on = model::DAILY_PRAYERS[i] == p;
                lv_obj_set_style_border_width(s_cell[i], on ? 2 : 0, 0);
                lv_obj_set_style_bg_opa(s_cell[i], on ? LV_OPA_20 : LV_OPA_TRANSP, 0);
                setRole(s_cellTime[i], on ? Role::ACCENT : Role::MAIN);
            }
        }
        if (secondsLeft < 0)
            secondsLeft = 0;
        lv_label_set_text_fmt(s_countdown, "%02ld:%02ld:%02ld", (long)(secondsLeft / 3600),
                              (long)(secondsLeft / 60 % 60), (long)(secondsLeft % 60));
    }

    void showWifiSetup(bool show)
    {
        if (show)
            lv_obj_clear_flag(s_wifi, LV_OBJ_FLAG_HIDDEN);
        else
            lv_obj_add_flag(s_wifi, LV_OBJ_FLAG_HIDDEN);
    }

    void setAzanCallback(void (*onTap)()) { s_onAzanTap = onTap; }

    void showSunrise(bool show)
    {
        if (show)
            lv_obj_clear_flag(s_sunrise, LV_OBJ_FLAG_HIDDEN);
        else
            lv_obj_add_flag(s_sunrise, LV_OBJ_FLAG_HIDDEN);
    }

    bool sunriseShown() { return !lv_obj_has_flag(s_sunrise, LV_OBJ_FLAG_HIDDEN); }

    void showAzan(bool show, model::Prayer p, bool preview, const char *label, bool showPrayer)
    {
        if (show)
        {
            lv_img_set_src(s_azanName, prayerName(p, true));
            lv_obj_align(s_azanName, LV_ALIGN_TOP_MID, 0, 72);
            if (preview)
            {
                lv_label_set_text(s_azanVoice, label);
                lv_obj_align(s_azanVoice, LV_ALIGN_TOP_MID, 0, showPrayer ? 28 : 62);
                lv_obj_clear_flag(s_azanVoice, LV_OBJ_FLAG_HIDDEN);
                lv_obj_add_flag(s_azanTitle, LV_OBJ_FLAG_HIDDEN);
            }
            else
            {
                lv_obj_add_flag(s_azanVoice, LV_OBJ_FLAG_HIDDEN);
                lv_obj_clear_flag(s_azanTitle, LV_OBJ_FLAG_HIDDEN);
            }
            if (preview && !showPrayer)
                lv_obj_add_flag(s_azanName, LV_OBJ_FLAG_HIDDEN);
            else
                lv_obj_clear_flag(s_azanName, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(s_azan, LV_OBJ_FLAG_HIDDEN);
        }
        else
        {
            lv_obj_add_flag(s_azan, LV_OBJ_FLAG_HIDDEN);
        }
    }

    void setWeather(const model::Weather &w)
    {
        if (!w.valid)
            return;
        lv_img_set_src(s_wxIcon, weatherIcon(w.sky, w.isDay, false));
        lv_label_set_text_fmt(s_wxTemp, "%d°C", (int)lroundf(w.temp));
    }

    void setCity(const char *city) { lv_label_set_text(s_city, city); }

    void setWifi(const model::WifiInfo &w)
    {
        // ein klares Symbol; auffällig (Akzent) nur bei schwachem Signal oder ohne Verbindung
        lv_img_set_src(s_wifiIcon, img_wifi_list[w.connected ? 1 : 0]);
        setRole(s_wifiIcon, w.connected && w.bars >= 2 ? Role::MAIN : Role::ACCENT);
    }


    void setAlarm(int minutes)
    {
        if (minutes < 0)
        {
            lv_obj_add_flag(s_alarmRow, LV_OBJ_FLAG_HIDDEN);
            return;
        }
        lv_label_set_text_fmt(s_alarmTime, "%02d:%02d", minutes / 60, minutes % 60);
        lv_obj_clear_flag(s_alarmRow, LV_OBJ_FLAG_HIDDEN);
    }


    void setHoliday(model::Holiday h)
    {
        if (h == model::NO_HOLIDAY)
        {
            lv_obj_add_flag(s_holiday, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(s_date, LV_OBJ_FLAG_HIDDEN);
            return;
        }
        lv_img_set_src(s_holiday, holidayText(h));
        lv_obj_set_pos(s_holiday, MARGIN + 2, 67); // Platz des Datums unter der Uhr
        lv_obj_clear_flag(s_holiday, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_date, LV_OBJ_FLAG_HIDDEN);
    }
}
