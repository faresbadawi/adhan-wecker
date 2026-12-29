// Automatisch erzeugt von tools/gen_assets.py – nicht von Hand bearbeiten.
// JosefinSans-Variable.ttf, 30 px, 4 bpp
#include "lvgl.h"



static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id 0 reserviert */,
    {.bitmap_index = 0, .adv_w = 219, .box_w = 14, .box_h = 12, .ofs_x = 0, .ofs_y = 0} /* U+002D */,
    {.bitmap_index = 84, .adv_w = 448, .box_w = 28, .box_h = 31, .ofs_x = 0, .ofs_y = 0} /* U+0030 */,
    {.bitmap_index = 518, .adv_w = 448, .box_w = 15, .box_h = 30, .ofs_x = 7, .ofs_y = 0} /* U+0031 */,
    {.bitmap_index = 743, .adv_w = 448, .box_w = 25, .box_h = 31, .ofs_x = 2, .ofs_y = 0} /* U+0032 */,
    {.bitmap_index = 1131, .adv_w = 448, .box_w = 24, .box_h = 31, .ofs_x = 2, .ofs_y = 0} /* U+0033 */,
    {.bitmap_index = 1503, .adv_w = 448, .box_w = 24, .box_h = 32, .ofs_x = 2, .ofs_y = 0} /* U+0034 */,
    {.bitmap_index = 1887, .adv_w = 448, .box_w = 24, .box_h = 31, .ofs_x = 2, .ofs_y = 0} /* U+0035 */,
    {.bitmap_index = 2259, .adv_w = 448, .box_w = 25, .box_h = 32, .ofs_x = 2, .ofs_y = 0} /* U+0036 */,
    {.bitmap_index = 2659, .adv_w = 448, .box_w = 22, .box_h = 30, .ofs_x = 3, .ofs_y = 0} /* U+0037 */,
    {.bitmap_index = 2989, .adv_w = 448, .box_w = 24, .box_h = 31, .ofs_x = 2, .ofs_y = 0} /* U+0038 */,
    {.bitmap_index = 3361, .adv_w = 448, .box_w = 24, .box_h = 31, .ofs_x = 2, .ofs_y = -1} /* U+0039 */,
    {.bitmap_index = 3733, .adv_w = 500, .box_w = 31, .box_h = 34, .ofs_x = 0, .ofs_y = 0} /* U+0043 */,
    {.bitmap_index = 4260, .adv_w = 205, .box_w = 13, .box_h = 32, .ofs_x = 0, .ofs_y = 0} /* U+00B0 */
};

static const lv_font_fmt_txt_cmap_t cmaps[] = {
    {.range_start = 45, .range_length = 1, .glyph_id_start = 1, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY},
    {.range_start = 48, .range_length = 10, .glyph_id_start = 2, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY},
    {.range_start = 67, .range_length = 1, .glyph_id_start = 12, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY},
    {.range_start = 176, .range_length = 1, .glyph_id_start = 13, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY}
};

static lv_font_fmt_txt_glyph_cache_t cache;

lv_font_fmt_txt_dsc_t font_temp_30_dsc = {
    .glyph_bitmap = NULL, // beim Start aus pack.z
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = 4,
    .bpp = 4,
    .kern_classes = 0,
    .bitmap_format = 0,
    .cache = &cache,
};

const lv_font_t font_temp_30 = {
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,
    .line_height = 46,
    .base_line = 12,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -2,
    .underline_thickness = 1,
    .dsc = &font_temp_30_dsc,
    .fallback = NULL,
    .user_data = NULL,
};
