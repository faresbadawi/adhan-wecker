// Bilal 7 Zoll (BOARD_CROWPANEL7, 800x480): Die Oberfläche ist in Einheiten der 3,5"-Uhr (480x320) gebaut.
// Hier werden alle Positionen, Größen und Abstände 1,5-fach umgerechnet; Schriften und Bilder sind dafür
// 1,5-fach erzeugt (tools/gen_assets.py --board crowpanel7). Die Breite in Einheiten ist 533 statt 480
// (theme::SCREEN_W), damit rechtsbündige und zentrierte Elemente die vollen 800 Pixel nutzen.
//
// Die Makros heißen wie die LVGL-Funktionen; ein Makro ersetzt sich nicht selbst, also ruft
// z. B. lv_obj_set_pos(o, x, y) die echte Funktion mit umgerechneten Werten auf.
// Nur in den Dateien wirksam, die theme.h nach lvgl.h einbinden (src/ui).
#pragma once

// Bildgröße (Pixel, z. B. img->header.w) in Einheiten der Oberfläche umrechnen
#ifdef BOARD_CROWPANEL7
#define ui_px(v) ((lv_coord_t)((v) * 2 / 3))
#elif defined(SIM_X2) // Simulator der Zentrale in doppelter Auflösung (website/sim)
#define ui_px(v) ((lv_coord_t)((v) / 2))
#else
#define ui_px(v) ((lv_coord_t)(v))
#endif

#if defined(BOARD_CROWPANEL7) || defined(SIM_X2)
#include <lvgl.h>

static inline lv_coord_t ui_s(lv_coord_t v)
{
    if (LV_COORD_IS_SPEC(v))
        return v; // LV_SIZE_CONTENT, LV_PCT(...)
#ifdef SIM_X2
    return (lv_coord_t)(2 * v);
#else
    return v >= 0 ? (lv_coord_t)((3 * v + 1) / 2) : (lv_coord_t)-((3 * -v + 1) / 2);
#endif
}

#define lv_obj_set_pos(o, x, y) lv_obj_set_pos(o, ui_s(x), ui_s(y))
#define lv_obj_set_x(o, x) lv_obj_set_x(o, ui_s(x))
#define lv_obj_set_y(o, y) lv_obj_set_y(o, ui_s(y))
#define lv_obj_set_size(o, w, h) lv_obj_set_size(o, ui_s(w), ui_s(h))
#define lv_obj_set_width(o, w) lv_obj_set_width(o, ui_s(w))
#define lv_obj_set_height(o, h) lv_obj_set_height(o, ui_s(h))
#define lv_obj_align(o, a, x, y) lv_obj_align(o, a, ui_s(x), ui_s(y))
#define lv_obj_align_to(o, b, a, x, y) lv_obj_align_to(o, b, a, ui_s(x), ui_s(y))
#define lv_obj_set_ext_click_area(o, s) lv_obj_set_ext_click_area(o, ui_s(s))
#define lv_obj_set_style_radius(o, v, s) lv_obj_set_style_radius(o, ui_s(v), s)
#define lv_obj_set_style_pad_column(o, v, s) lv_obj_set_style_pad_column(o, ui_s(v), s)
#define lv_obj_set_style_pad_row(o, v, s) lv_obj_set_style_pad_row(o, ui_s(v), s)
#define lv_obj_set_style_pad_top(o, v, s) lv_obj_set_style_pad_top(o, ui_s(v), s)
#define lv_obj_set_style_pad_bottom(o, v, s) lv_obj_set_style_pad_bottom(o, ui_s(v), s)
#define lv_obj_set_style_pad_left(o, v, s) lv_obj_set_style_pad_left(o, ui_s(v), s)
#define lv_obj_set_style_pad_right(o, v, s) lv_obj_set_style_pad_right(o, ui_s(v), s)
#define lv_obj_set_style_pad_all(o, v, s) lv_obj_set_style_pad_all(o, ui_s(v), s)
#define lv_obj_set_style_border_width(o, v, s) lv_obj_set_style_border_width(o, ui_s(v), s)
#define lv_obj_set_style_line_width(o, v, s) lv_obj_set_style_line_width(o, ui_s(v), s)
#define lv_qrcode_create(p, size, d, l) lv_qrcode_create(p, ui_s(size), d, l)

#endif
