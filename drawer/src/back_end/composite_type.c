#include "composite_type.h"

static DrawObjType type_map[COMPTYPE_NUMBER];
static have_init = false;

void composite_type_init(void) {
    type_map[SVGCANVAS] = comp_obj_alloc_custom_comp_type();
    type_map[SVGGROUP] = comp_obj_alloc_custom_comp_type();
    type_map[SEQUENCE] = comp_obj_alloc_custom_comp_type();
    type_map[TREE] = comp_obj_alloc_custom_comp_type();
    have_init = true;
}

DrawObjType composite_type_get_DrawObjType(CompType t) {
    if (have_init == false) {
        composite_type_init();
    }
    return type_map[t];
}