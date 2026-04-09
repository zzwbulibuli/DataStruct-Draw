#include "layout.h"
#include "layout_ds.h"
#include "layout_scene.h"

static bool layout_config_init_finihed = false;

void layout(DrawObj_Global_ID obj_root) {
    LayoutFunc func = layout_config_get_func(draw_obj_get_type(obj_root));
    if (func) { func(obj_root); }
    draw_obj_set_transform_coord(obj_root, 0.0f, 0.0f);
}