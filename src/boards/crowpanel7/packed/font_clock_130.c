// Automatisch erzeugt von tools/gen_assets.py – nicht von Hand bearbeiten.
// JosefinSans-Variable.ttf, 130 px, 4 bpp
#include "lvgl.h"



static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id 0 reserviert */,
    {.bitmap_index = 0, .adv_w = 942, .box_w = 59, .box_h = 43, .ofs_x = 0, .ofs_y = 0} /* U+002D */,
    {.bitmap_index = 1269, .adv_w = 1931, .box_w = 121, .box_h = 130, .ofs_x = 0, .ofs_y = -1} /* U+0030 */,
    {.bitmap_index = 9134, .adv_w = 1931, .box_w = 61, .box_h = 128, .ofs_x = 30, .ofs_y = 0} /* U+0031 */,
    {.bitmap_index = 13038, .adv_w = 1931, .box_w = 99, .box_h = 129, .ofs_x = 11, .ofs_y = 0} /* U+0032 */,
    {.bitmap_index = 19424, .adv_w = 1931, .box_w = 101, .box_h = 129, .ofs_x = 10, .ofs_y = -2} /* U+0033 */,
    {.bitmap_index = 25939, .adv_w = 1931, .box_w = 101, .box_h = 130, .ofs_x = 10, .ofs_y = 0} /* U+0034 */,
    {.bitmap_index = 32504, .adv_w = 1931, .box_w = 103, .box_h = 129, .ofs_x = 9, .ofs_y = -2} /* U+0035 */,
    {.bitmap_index = 39148, .adv_w = 1931, .box_w = 103, .box_h = 128, .ofs_x = 9, .ofs_y = -2} /* U+0036 */,
    {.bitmap_index = 45740, .adv_w = 1931, .box_w = 93, .box_h = 128, .ofs_x = 14, .ofs_y = 0} /* U+0037 */,
    {.bitmap_index = 51692, .adv_w = 1931, .box_w = 100, .box_h = 131, .ofs_x = 10, .ofs_y = -2} /* U+0038 */,
    {.bitmap_index = 58242, .adv_w = 1931, .box_w = 103, .box_h = 127, .ofs_x = 9, .ofs_y = -2} /* U+0039 */,
    {.bitmap_index = 64783, .adv_w = 549, .box_w = 34, .box_h = 64, .ofs_x = 0, .ofs_y = 0} /* U+003A */
};

static const lv_font_fmt_txt_cmap_t cmaps[] = {
    {.range_start = 45, .range_length = 1, .glyph_id_start = 1, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY},
    {.range_start = 48, .range_length = 11, .glyph_id_start = 2, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY}
};

static lv_font_fmt_txt_glyph_cache_t cache;

lv_font_fmt_txt_dsc_t font_clock_130_dsc = {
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

const lv_font_t font_clock_130 = {
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,
    .line_height = 196,
    .base_line = 49,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -2,
    .underline_thickness = 1,
    .dsc = &font_clock_130_dsc,
    .fallback = NULL,
    .user_data = NULL,
};
