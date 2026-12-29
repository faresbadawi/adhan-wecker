// Automatisch erzeugt von tools/gen_assets.py – nicht von Hand bearbeiten.
// JosefinSans-Variable.ttf, 52 px, 4 bpp
#include "lvgl.h"



static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id 0 reserviert */,
    {.bitmap_index = 0, .adv_w = 380, .box_w = 24, .box_h = 21, .ofs_x = 0, .ofs_y = 0} /* U+002D */,
    {.bitmap_index = 252, .adv_w = 778, .box_w = 49, .box_h = 53, .ofs_x = 0, .ofs_y = 0} /* U+0030 */,
    {.bitmap_index = 1551, .adv_w = 778, .box_w = 26, .box_h = 52, .ofs_x = 11, .ofs_y = 0} /* U+0031 */,
    {.bitmap_index = 2227, .adv_w = 778, .box_w = 43, .box_h = 52, .ofs_x = 3, .ofs_y = 0} /* U+0032 */,
    {.bitmap_index = 3345, .adv_w = 778, .box_w = 41, .box_h = 53, .ofs_x = 4, .ofs_y = -1} /* U+0033 */,
    {.bitmap_index = 4432, .adv_w = 778, .box_w = 42, .box_h = 53, .ofs_x = 3, .ofs_y = 0} /* U+0034 */,
    {.bitmap_index = 5545, .adv_w = 778, .box_w = 41, .box_h = 53, .ofs_x = 4, .ofs_y = -1} /* U+0035 */,
    {.bitmap_index = 6632, .adv_w = 778, .box_w = 43, .box_h = 54, .ofs_x = 3, .ofs_y = -1} /* U+0036 */,
    {.bitmap_index = 7793, .adv_w = 778, .box_w = 38, .box_h = 52, .ofs_x = 5, .ofs_y = 0} /* U+0037 */,
    {.bitmap_index = 8781, .adv_w = 778, .box_w = 41, .box_h = 54, .ofs_x = 4, .ofs_y = -1} /* U+0038 */,
    {.bitmap_index = 9888, .adv_w = 778, .box_w = 42, .box_h = 54, .ofs_x = 3, .ofs_y = -2} /* U+0039 */,
    {.bitmap_index = 11022, .adv_w = 221, .box_w = 14, .box_h = 30, .ofs_x = 0, .ofs_y = 0} /* U+003A */
};

static const lv_font_fmt_txt_cmap_t cmaps[] = {
    {.range_start = 45, .range_length = 1, .glyph_id_start = 1, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY},
    {.range_start = 48, .range_length = 11, .glyph_id_start = 2, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY}
};

static lv_font_fmt_txt_glyph_cache_t cache;

lv_font_fmt_txt_dsc_t font_count_52_dsc = {
    .glyph_bitmap = NULL, // beim Start aus pack.z
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = 2,
    .bpp = 4,
    .kern_classes = 0,
    .bitmap_format = 0,
    .cache = &cache,
};

const lv_font_t font_count_52 = {
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,
    .line_height = 79,
    .base_line = 20,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -2,
    .underline_thickness = 1,
    .dsc = &font_count_52_dsc,
    .fallback = NULL,
    .user_data = NULL,
};
