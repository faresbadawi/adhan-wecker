#include "theme.h"
#include "services/fs_main.h"

#ifdef BOARD_CROWPANEL7
namespace board7
{
    bool builtinBackground(uint8_t *dst, size_t size); // src/boards/crowpanel7/hal7.cpp
}
#endif

namespace theme
{
    static lv_style_t s_style[3];
    static lv_color_t s_color[3] = {lv_color_hex(0xF4F1EA), lv_color_hex(0xC9A45C), lv_color_hex(0x8C978F)};

    static lv_style_t s_surface;
    static lv_color_t s_surfaceColor = lv_color_hex(0x040607);

    static bool s_light = false;

    bool light() { return s_light; }
    lv_color_t surfaceColor() { return s_surfaceColor; }
    void surface(lv_obj_t *obj) { lv_obj_add_style(obj, &s_surface, 0); } // nach setRole aufrufen (hat dann Vorrang)

    static void applyStyle(Role r)
    {
        lv_style_t *st = &s_style[(int)r];
        const lv_color_t c = s_color[(int)r];
        lv_style_set_text_color(st, c);
        lv_style_set_img_recolor(st, c);
        lv_style_set_img_recolor_opa(st, LV_OPA_COVER);
        lv_style_set_line_color(st, c);
        lv_style_set_border_color(st, c);
        lv_style_set_bg_color(st, c);
    }

    void begin()
    {
        for (int i = 0; i < 3; i++)
        {
            lv_style_init(&s_style[i]);
            applyStyle((Role)i);
        }
        lv_style_init(&s_surface);
        lv_style_set_bg_color(&s_surface, s_surfaceColor);
    }

    void setPalette(uint32_t main, uint32_t accent, uint32_t muted)
    {
        const uint32_t hex[3] = {main, accent, muted};
        for (int i = 0; i < 3; i++)
        {
            s_color[i] = lv_color_hex(hex[i]);
            applyStyle((Role)i);
            lv_obj_report_style_change(&s_style[i]);
        }
        // dunkle Hauptschrift: Karten hell, sonst dunkel
        s_light = ((main >> 16 & 255) * 3 + (main >> 8 & 255) * 6 + (main & 255)) < 1280;
        s_surfaceColor = lv_color_hex(s_light ? 0xFFFFFF : 0x040607);
        lv_style_set_bg_color(&s_surface, s_surfaceColor);
        lv_obj_report_style_change(&s_surface);
    }

    void setRole(lv_obj_t *obj, Role role)
    {
        for (lv_style_t &st : s_style)
            lv_obj_remove_style(obj, &st, 0);
        lv_obj_add_style(obj, &s_style[(int)role], 0);
    }

    lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, Role role, const char *text)
    {
        lv_obj_t *l = lv_label_create(parent);
        lv_obj_set_style_text_font(l, font, 0);
        setRole(l, role);
        lv_label_set_text(l, text);
        return l;
    }

    lv_obj_t *image(lv_obj_t *parent, const lv_img_dsc_t *src, Role role)
    {
        lv_obj_t *i = lv_img_create(parent);
        if (src)
            lv_img_set_src(i, src);
        setRole(i, role);
        return i;
    }

    // ---------- Hintergrund aus dem LittleFS

    static lv_img_dsc_t s_bg;
    static uint8_t *s_bgData;
    static lv_obj_t *s_bgObjs[4];
    static int s_bgCount = 0;

    lv_obj_t *background(lv_obj_t *parent)
    {
        lv_obj_t *i = lv_img_create(parent);
        if (s_bgData)
            lv_img_set_src(i, &s_bg);
        if (s_bgCount < 4)
            s_bgObjs[s_bgCount++] = i;
        return i;
    }

    bool setBackground(const char *name)
    {
        constexpr size_t SIZE = BG_W * BG_H * 2; // RGB565
        // "hell": heller Grund für das weiße Gehäuse, aus dem Sternmuster berechnet (braucht keine eigene Datei)
        const bool lightBg = strcmp(name, LIGHT_BG) == 0;
        char path[48];
        snprintf(path, sizeof(path), "/bg/%s.bin", lightBg ? "muster" : name);
        File f = LittleFS.open(path, "r");
#ifdef BOARD_CROWPANEL7
        // "noir" steckt auch in der Firmware: so sieht die Uhr ohne SD-Karte genauso aus
        if ((!f || f.size() != SIZE) && strcmp(name, "noir") == 0)
        {
            if (!s_bgData)
                s_bgData = (uint8_t *)heap_caps_malloc(SIZE, MALLOC_CAP_SPIRAM);
            if (!s_bgData || !board7::builtinBackground(s_bgData, SIZE))
                return false;
            setBackgroundPixels(s_bgData);
            return true;
        }
#endif
        if (!f || f.size() != SIZE)
        {
            Serial.printf("Hintergrund %s fehlt oder hat falsche Groesse\n", path);
            return false;
        }
        if (!s_bgData)
            s_bgData = (uint8_t *)heap_caps_malloc(SIZE, MALLOC_CAP_SPIRAM);
        if (!s_bgData)
            return false;
        f.read(s_bgData, SIZE);
        f.close();
        if (lightBg)
        {
            // dunkles Muster umkehren: Elfenbein, die Linien etwas dunkler und wärmer
            for (size_t i = 0; i < SIZE; i += 2)
            {
                const uint16_t v = s_bgData[i] << 8 | s_bgData[i + 1]; // RGB565, hohes Byte zuerst
                const int l = max(max((v >> 11) << 3, ((v >> 5) & 63) << 2), (v & 31) << 3);
                const int k = max(0, l - 16);
                const uint16_t o = ((250 - k * 9 / 8) >> 3) << 11 | ((246 - k * 10 / 8) >> 2) << 5 | (max(0, 237 - k * 13 / 8) >> 3);
                s_bgData[i] = o >> 8;
                s_bgData[i + 1] = o & 255;
            }
        }

        setBackgroundPixels(s_bgData);
        return true;
    }

    void setBackgroundPixels(uint8_t *data)
    {
        s_bgData = data;
        s_bg.header.cf = LV_IMG_CF_TRUE_COLOR;
        s_bg.header.w = BG_W;
        s_bg.header.h = BG_H;
        s_bg.data_size = BG_W * BG_H * 2;
        s_bg.data = s_bgData;
        lv_img_cache_invalidate_src(&s_bg);
        for (int i = 0; i < s_bgCount; i++)
        {
            lv_img_set_src(s_bgObjs[i], &s_bg);
            lv_obj_invalidate(s_bgObjs[i]);
        }
    }

    lv_obj_t *box(lv_obj_t *parent)
    {
        lv_obj_t *o = lv_obj_create(parent);
        lv_obj_remove_style_all(o);
        lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
        return o;
    }

    void divider(lv_obj_t *parent, lv_coord_t cx, lv_coord_t y, lv_coord_t halfWidth)
    {
#ifdef BOARD_CROWPANEL7
        // Linienpunkte sind Pixel: hier selbst umrechnen
        static const lv_point_t DIAMOND[] = {{0, 9}, {9, 0}, {18, 9}, {9, 18}, {0, 9}};
        cx = ui_s(cx);
        y = ui_s(y);
        halfWidth = ui_s(halfWidth);
        constexpr lv_coord_t GAP = 21, HALF = 9;
#elif defined(SIM_X2)
        static const lv_point_t DIAMOND[] = {{0, 12}, {12, 0}, {24, 12}, {12, 24}, {0, 12}};
        cx = ui_s(cx);
        y = ui_s(y);
        halfWidth = ui_s(halfWidth);
        constexpr lv_coord_t GAP = 28, HALF = 12;
#else
        static const lv_point_t DIAMOND[] = {{0, 6}, {6, 0}, {12, 6}, {6, 12}, {0, 6}};
        constexpr lv_coord_t GAP = 14, HALF = 6;
#endif
        // lv_line merkt sich nur den Zeiger, deshalb eigene Punkte pro Aufruf
        auto *left = new lv_point_t[2]{{(lv_coord_t)(cx - halfWidth), y}, {(lv_coord_t)(cx - GAP), y}};
        auto *right = new lv_point_t[2]{{(lv_coord_t)(cx + GAP), y}, {(lv_coord_t)(cx + halfWidth), y}};

        for (lv_point_t *pts : {left, right})
        {
            lv_obj_t *l = lv_line_create(parent);
            lv_line_set_points(l, pts, 2);
            setRole(l, Role::ACCENT);
            lv_obj_set_style_line_opa(l, LV_OPA_70, 0);
            lv_obj_set_style_line_width(l, 2, 0);
            lv_obj_set_style_line_rounded(l, true, 0);
        }
        lv_obj_t *d = lv_line_create(parent);
        lv_line_set_points(d, DIAMOND, 5);
#ifdef BOARD_CROWPANEL7
        lv_obj_set_pos(d, (cx - HALF) * 2 / 3, (y - HALF) * 2 / 3); // das Makro rechnet wieder 1,5-fach
#elif defined(SIM_X2)
        lv_obj_set_pos(d, (cx - HALF) / 2, (y - HALF) / 2);
#else
        lv_obj_set_pos(d, cx - HALF, y - HALF);
#endif
        setRole(d, Role::ACCENT);
        lv_obj_set_style_line_opa(d, LV_OPA_COVER, 0);
        lv_obj_set_style_line_width(d, 2, 0);
    }

    extern "C" const lv_img_dsc_t *const img_wx_sm_list[10];
    extern "C" const lv_img_dsc_t *const img_wx_lg_list[10];

    const lv_img_dsc_t *weatherIcon(model::Sky sky, bool isDay, bool large)
    {
        // Reihenfolge wie SKY_ICONS in tools/gen_assets.py: model::Sky, dann Nacht klar, Nacht teils bewölkt
        int idx = (int)sky;
        if (!isDay && sky == model::Sky::CLEAR)
            idx = 8;
        else if (!isDay && sky == model::Sky::PARTLY_CLOUDY)
            idx = 9;
        return (large ? img_wx_lg_list : img_wx_sm_list)[idx];
    }

    using lang::text;
    const lv_img_dsc_t *skyText(model::Sky sky) { return text(TXT_SKY_0 + (int)sky); }
    const lv_img_dsc_t *weekday(int wday) { return text(TXT_WDAY_0 + constrain(wday, 0, 6)); }
    const lv_img_dsc_t *hijriMonth(int month) { return text(TXT_HMONTH_0 + constrain(month, 1, 12) - 1); }
    const lv_img_dsc_t *hijriMonthSmall(int month) { return text(TXT_HMONTH_SM_0 + constrain(month, 1, 12) - 1); }
    const lv_img_dsc_t *weekdayShort(int wday) { return text(TXT_WSHORT_0 + constrain(wday, 0, 6)); }
    const lv_img_dsc_t *gregMonth(int month) { return text(TXT_GMONTH_0 + constrain(month, 1, 12) - 1); }

    static bool s_friday = false;
    void setFriday(bool friday) { s_friday = friday; }

    const lv_img_dsc_t *prayerName(model::Prayer p, bool large)
    {
        int i = p < model::PRAYER_COUNT ? p : 0;
        if (p == model::DHUHR && s_friday)
            i = model::PRAYER_COUNT; // Eintrag nach den sechs Zeiten: Jumu'a
        return text((large ? TXT_PRAYER_LG_0 : TXT_PRAYER_0) + i);
    }

    const lv_img_dsc_t *holidayText(model::Holiday h) { return text(TXT_HOLIDAY_0 + (h < 0 ? 0 : h)); }

    void alignStart(lv_obj_t *obj, lv_coord_t x, lv_coord_t y)
    {
        if (lang::rtl())
            lv_obj_align(obj, LV_ALIGN_TOP_RIGHT, -x, y);
        else
            lv_obj_align(obj, LV_ALIGN_TOP_LEFT, x, y);
    }
}
