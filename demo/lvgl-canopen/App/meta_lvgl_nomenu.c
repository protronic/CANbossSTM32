/**
 * Bindet den LVGL-Helfer od/meta_lvgl.c (unveraenderte Kopie aus dem CANopenEditor) ohne
 * seinen Menueteil ein.
 *
 * meta_lvgl_menu_create() baut ein lv_menu und nutzt lv_obj_add_flag() /
 * lv_obj_remove_flag(). Beides gibt es im LVGL-Stand dieser Demo (protronic/lvgl,
 * 10.0.0-dev, siehe cmake/dependencies.cmake) nicht, und die Oberflaeche nutzt die
 * Menuestruktur noch nicht. Der Menueteil des Helfers haengt an META_MENU_COUNT aus
 * meta.h; ohne dieses Makro wird er nicht uebersetzt. meta_lvgl_menu_label() und
 * meta_lvgl_menu_create() sind damit deklariert, aber nicht vorhanden (Linkfehler bei
 * Verwendung).
 *
 * Im Build steht diese Datei anstelle von od/meta_lvgl.c.
 */
#include "meta_lvgl.h"

#undef META_MENU_COUNT

#include "meta_lvgl.c"
