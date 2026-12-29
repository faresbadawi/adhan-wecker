// Automatisch erzeugt von tools/gen_assets.py – nicht von Hand bearbeiten.
// JosefinSans-Variable.ttf, 64 px, 4 bpp
#include "lvgl.h"



static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id 0 reserviert */,
    {.bitmap_index = 0, .adv_w = 467, .box_w = 29, .box_h = 25, .ofs_x = 0, .ofs_y = 0} /* U+002D */,
    {.bitmap_index = 363, .adv_w = 957, .box_w = 60, .box_h = 65, .ofs_x = 0, .ofs_y = 0} /* U+0030 */,
    {.bitmap_index = 2313, .adv_w = 957, .box_w = 32, .box_h = 64, .ofs_x = 14, .ofs_y = 0} /* U+0031 */,
    {.bitmap_index = 3337, .adv_w = 957, .box_w = 52, .box_h = 65, .ofs_x = 4, .ofs_y = 0} /* U+0032 */,
    {.bitmap_index = 5027, .adv_w = 957, .box_w = 50, .box_h = 65, .ofs_x = 5, .ofs_y = -1} /* U+0033 */,
    {.bitmap_index = 6652, .adv_w = 957, .box_w = 51, .box_h = 66, .ofs_x = 4, .ofs_y = 0} /* U+0034 */,
    {.bitmap_index = 8335, .adv_w = 957, .box_w = 50, .box_h = 65, .ofs_x = 5, .ofs_y = -1} /* U+0035 */,
    {.bitmap_index = 9960, .adv_w = 957, .box_w = 52, .box_h = 66, .ofs_x = 4, .ofs_y = -1} /* U+0036 */,
    {.bitmap_index = 11676, .adv_w = 957, .box_w = 47, .box_h = 64, .ofs_x = 6, .ofs_y = 0} /* U+0037 */,
    {.bitmap_index = 13180, .adv_w = 957, .box_w = 50, .box_h = 66, .ofs_x = 5, .ofs_y = -1} /* U+0038 */,
    {.bitmap_index = 14830, .adv_w = 957, .box_w = 52, .box_h = 65, .ofs_x = 4, .ofs_y = -2} /* U+0039 */,
    {.bitmap_index = 16520, .adv_w = 1066, .box_w = 67, .box_h = 72, .ofs_x = 0, .ofs_y = -1} /* U+0043 */,
    {.bitmap_index = 18932, .adv_w = 438, .box_w = 27, .box_h = 65, .ofs_x = 0, .ofs_y = 0} /* U+00B0 */
};

static const lv_font_fmt_txt_cmap_t cmaps[] = {
    {.range_start = 45, .range_length = 1, .glyph_id_start = 1, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY},
    {.range_start = 48, .range_length = 10, .glyph_id_start = 2, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY},
    {.range_start = 67, .range_length = 1, .glyph_id_start = 12, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY},
    {.range_start = 176, .range_length = 1, .glyph_id_start = 13, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY}
};

static lv_font_fmt_txt_glyph_cache_t cache;

lv_font_fmt_txt_dsc_t font_temp_64_dsc = {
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

const lv_font_t font_temp_64 = {
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,
    .line_height = 96,
    .base_line = 24,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -2,
    .underline_thickness = 1,
    .dsc = &font_temp_64_dsc,
    .fallback = NULL,
    .user_data = NULL,
};
