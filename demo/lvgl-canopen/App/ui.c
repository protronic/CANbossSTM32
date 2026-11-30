/**
 * Bedienoberflaeche der CANopen-Demo "Demo-IO" (Node 16) fuer LVGL 9.
 *
 * Alle Texte zu Objektverzeichniseintraegen (Label, Einheit, Wertetexte,
 * Tooltips) kommen aus od/meta.c; Skalierungen aus meta_multiplier() /
 * meta_decimals(). Siehe AGENTS.md und od/meta_lvgl.h.
 *
 * Aufbau: Kopfzeile mit Wortmarke, CANopen-Status und Sprachauswahl, darunter
 * eine senkrecht scrollbare Seite mit Gruppenkarten.
 *
 * Rohwerte werden in ui_update() unter app_canopen_od_lock() in lokale
 * Variablen kopiert, danach entsperrt und erst dann an LVGL uebergeben.
 */
#include "lvgl.h"
#include "ui.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "app_canopen.h"
#include "meta.h"
#include "meta_lvgl.h"
#include "ui_brand.h"

/* CANopenNode-Typen (bool_t, float32_t, OD_t) fuer OD.h */
#include "301/CO_ODinterface.h"
#include "OD.h"

/* Anzahl der Eintraege je Array (OD_CNT_ARR_... aus OD.h) */
#define UI_OUT_COUNT  4u
#define UI_AIN_COUNT  4u
#define UI_DIN_COUNT  4u
#define UI_PARAM_COUNT 2u

/* --- Zustand der Oberflaeche ------------------------------------------- */

/* Digitaler Ausgang: Eintrag, OD-Array-Index und Auswahlfeld */
typedef struct {
    meta_id_t id;
    uint8_t idx;
    lv_obj_t *dropdown; /* NULL, wenn der Eintrag keine Wertetexte hat */
} ui_output_t;

/* Zeile aus einem Objektverzeichnis-Adresspaar (Rezept ui_param_list) */
typedef struct {
    uint16_t index;
    uint8_t sub;
    meta_id_t id;
    lv_obj_t *value;
    int32_t last;
    bool valid;
} ui_param_t;

static lv_obj_t *lbl_status;
static lv_obj_t *dd_language;

static ui_output_t outputs[UI_OUT_COUNT];

static lv_obj_t *lbl_ain[UI_AIN_COUNT];
static int32_t last_ain[UI_AIN_COUNT];
static bool valid_ain[UI_AIN_COUNT];

static lv_obj_t *lbl_din[UI_DIN_COUNT];
static int32_t last_din[UI_DIN_COUNT];
static bool valid_din[UI_DIN_COUNT];

static lv_obj_t *lbl_temp;
static int32_t last_temp;
static bool valid_temp;

static lv_obj_t *lbl_setpoint;
static int32_t last_setpoint;
static bool valid_setpoint;

static lv_obj_t *lbl_name;
static char last_name[9];

static ui_param_t params[UI_PARAM_COUNT] = {
    { 0x2002u, 0u, META_ID_NONE, NULL, 0, false }, /* Ausgangsmaske */
    { 0x2103u, 0u, META_ID_NONE, NULL, 0, false }, /* Filterzeit */
};

static meta_lang_t last_language;
static char last_status[64];

/* Feste Eintraege: die Konstanten kommen aus meta.h (Regel 4). */
static const meta_id_t output_ids[UI_OUT_COUNT] = {
    META_H2000_01, META_H2000_02, META_H2000_03, META_H2000_04,
};
static const meta_id_t ain_ids[UI_AIN_COUNT] = {
    META_H2001_01, META_H2001_02, META_H2001_03, META_H2001_04,
};
static const meta_id_t din_ids[UI_DIN_COUNT] = {
    META_H2003_01, META_H2003_02, META_H2003_03, META_H2003_04,
};

/* --- Kleine Texthelfer (kein Gleitkomma-printf) ------------------------ */

/* NMT-Zustaende sind Firmware-Texte, keine Texte aus dem Objektverzeichnis. */
static const char *state_name(app_canopen_state_t state)
{
    switch (state) {
    case APP_CANOPEN_OFFLINE:
        return "OFFLINE";
    case APP_CANOPEN_INITIALIZING:
        return "INITIALIZING";
    case APP_CANOPEN_PRE_OPERATIONAL:
        return "PRE-OPERATIONAL";
    case APP_CANOPEN_OPERATIONAL:
        return "OPERATIONAL";
    case APP_CANOPEN_STOPPED:
        return "STOPPED";
    }
    return "?";
}

static size_t sb_add(char *buf, size_t size, size_t pos, const char *s)
{
    while (s != NULL && *s != '\0' && pos + 1u < size) {
        buf[pos++] = *s++;
    }
    if (size != 0u) {
        buf[pos < size ? pos : size - 1u] = '\0';
    }
    return pos;
}

static size_t sb_u32(char *buf, size_t size, size_t pos, uint32_t value, uint8_t width)
{
    char digits[10];
    uint8_t n = 0u;

    do {
        digits[n++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value != 0u || n < width);

    while (n > 0u && pos + 1u < size) {
        buf[pos++] = digits[--n];
    }
    if (size != 0u) {
        buf[pos < size ? pos : size - 1u] = '\0';
    }
    return pos;
}

static void status_update(void)
{
    char text[64];
    size_t pos = 0u;

    pos = sb_add(text, sizeof text, pos, state_name(app_canopen_state()));
    if (app_canopen_bus_error()) {
        pos = sb_add(text, sizeof text, pos, "  BUS ERR");
    }
    pos = sb_add(text, sizeof text, pos, "\nNode ");
    pos = sb_u32(text, sizeof text, pos, app_canopen_node_id(), 1u);
    pos = sb_add(text, sizeof text, pos, "  ");
    pos = sb_u32(text, sizeof text, pos, app_canopen_bitrate_kbit(), 1u);
    (void)sb_add(text, sizeof text, pos, " kbit/s");

    if (strcmp(last_status, text) != 0) {
        lv_label_set_text(lbl_status, text);
        memcpy(last_status, text, sizeof last_status);
    }
}

/* --- Wertedarstellung -------------------------------------------------- */

/*
 * meta_lvgl_format() erwartet einen int32-Rohwert. Die Temperatur 0x2100 ist
 * REAL32; ihr Multiplikator kommt aus meta.c (hier 1.0, keine Nachkommastellen).
 * Deshalb den physikalischen Wert durch meta_multiplier() teilen und runden:
 * der Rohwert, den meta_lvgl_format() wieder mit demselben Multiplikator
 * anzeigt, entspricht so der gemessenen Temperatur (Regel 1: keine eigene
 * Skalierung, keine eigene Einheit).
 */
static int32_t raw_from_display(meta_id_t id, float displayed)
{
    float multiplier = meta_multiplier(id);
    float raw;

    if (displayed != displayed) { /* NaN */
        displayed = 0.0f;
    }
    if (displayed > 2147483000.0f) {
        displayed = 2147483000.0f;
    }
    if (displayed < -2147483000.0f) {
        displayed = -2147483000.0f;
    }
    raw = (multiplier != 0.0f) ? displayed / multiplier : displayed;
    return (int32_t)(raw < 0.0f ? raw - 0.5f : raw + 0.5f);
}

/* Setzt den Wertetext nur bei geaendertem Rohwert oder nach Sprachwechsel. */
static void value_update(lv_obj_t *label, meta_id_t id, int32_t raw,
                         int32_t *last, bool *valid, bool force)
{
    char text[40];

    if (!force && *valid && raw == *last) {
        return;
    }
    lv_label_set_text(label, meta_lvgl_format(id, raw, text, sizeof text));
    *last = raw;
    *valid = true;
}

/* Waehlt in einem Auswahlfeld den Wert (nicht die Listenposition) aus. */
static void choice_select(lv_obj_t *dropdown, meta_id_t id, int32_t value)
{
    uint16_t count = meta_value_count(id);
    uint16_t n;

    for (n = 0; n < count; n++) {
        int32_t v;
        if (meta_value_at(id, n, &v) != NULL && v == value) {
            lv_dropdown_set_selected(dropdown, (uint32_t)n);
            return;
        }
    }
}

/* --- Ereignisse -------------------------------------------------------- */

/* Auswahl eines digitalen Ausgangs: schreibt den Rohwert ins Objektverzeichnis. */
static void out_choice_cb(lv_event_t *e)
{
    ui_output_t *out = (ui_output_t *)lv_event_get_user_data(e);
    int32_t value;

    if (out == NULL) {
        return;
    }
    if (!meta_lvgl_dropdown_value(lv_event_get_target_obj(e), out->id, &value)) {
        return;
    }
    app_canopen_od_lock();
    OD_RAM.x2000_digitaleAusgaenge[out->idx] = (value != 0);
    app_canopen_od_unlock();
}

/*
 * Sollwert um eine angezeigte Einheit veraendern. Der Schritt wird ueber
 * meta_multiplier() in Rohwerte umgerechnet (kein fest verdrahteter Faktor).
 */
static void setpoint_step(meta_id_t id, int direction)
{
    int32_t step = raw_from_display(id, 1.0f);
    int32_t value;

    if (step < 1) {
        step = 1;
    }
    app_canopen_od_lock();
    value = OD_RAM.x2101_sollwert;
    value += (int32_t)direction * step;
    if (value > INT16_MAX) {
        value = INT16_MAX;
    }
    if (value < INT16_MIN) {
        value = INT16_MIN;
    }
    OD_RAM.x2101_sollwert = (int16_t)value;
    app_canopen_od_unlock();
}

static void setpoint_dec_cb(lv_event_t *e)
{
    meta_id_t id = (meta_id_t)(uintptr_t)lv_event_get_user_data(e);
    setpoint_step(id, -1);
}

static void setpoint_inc_cb(lv_event_t *e)
{
    meta_id_t id = (meta_id_t)(uintptr_t)lv_event_get_user_data(e);
    setpoint_step(id, +1);
}

/* Sprachwechsel nur ueber meta_lvgl_set_language(); danach eigene Texte neu setzen. */
static void language_cb(lv_event_t *e)
{
    lv_obj_t *dropdown = lv_event_get_target_obj(e);

    meta_lvgl_set_language((meta_lang_t)lv_dropdown_get_selected(dropdown));
    ui_update();
}

/* --- Aufbau ------------------------------------------------------------ */

static lv_obj_t *ui_group(lv_obj_t *parent)
{
    lv_obj_t *group = lv_obj_create(parent);

    lv_obj_set_width(group, LV_PCT(100));
    lv_obj_set_height(group, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(group, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(group, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(group, 8, 0);
    lv_obj_set_style_pad_row(group, 6, 0);
    lv_obj_set_style_radius(group, 8, 0);
    lv_obj_set_style_bg_color(group, lv_color_hex(UI_BRAND_CARD_HEX), 0);
    lv_obj_set_style_bg_opa(group, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(group, 0, 0);
    lv_obj_set_scroll_dir(group, LV_DIR_NONE);
    lv_obj_set_scrollbar_mode(group, LV_SCROLLBAR_MODE_OFF);
    return group;
}

/* Titel eines ARRAY/RECORD (Rezept ui_group_title). */
static void ui_group_title(lv_obj_t *parent, uint16_t index)
{
    lv_obj_t *label = lv_label_create(parent);

    lv_obj_set_width(label, LV_PCT(100));
    lv_obj_set_style_text_font(label, &ui_font_16, 0);
    lv_obj_set_height(label, lv_font_get_line_height(&ui_font_16));
    lv_obj_set_style_text_color(label, lv_color_hex(UI_BRAND_ACCENT_HEX), 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT); /* vor meta_lvgl_label() */
    meta_lvgl_label(label, meta_find_object(index), META_TEXT_LABEL);
}

/* Zeile "Label ... Wert" (Rezept ui_value_row). */
static lv_obj_t *ui_value_row(lv_obj_t *parent, meta_id_t id, lv_obj_t **value_label)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_t *name = lv_label_create(row);

    lv_obj_set_width(row, LV_PCT(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(row, 0, 0);
    lv_obj_set_style_pad_column(row, 8, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_scroll_dir(row, LV_DIR_NONE);
    lv_obj_set_scrollbar_mode(row, LV_SCROLLBAR_MODE_OFF);

    lv_obj_set_flex_grow(name, 1);
    lv_obj_set_height(name, lv_font_get_line_height(&ui_font_16));
    lv_obj_set_style_text_font(name, &ui_font_16, 0);
    lv_label_set_long_mode(name, LV_LABEL_LONG_DOT); /* vor meta_lvgl_label() */
    meta_lvgl_label(name, id, META_TEXT_LABEL);

    *value_label = lv_label_create(row);
    lv_obj_set_width(*value_label, 110);
    lv_obj_set_height(*value_label, lv_font_get_line_height(&ui_font_16));
    lv_obj_set_style_text_font(*value_label, &ui_font_16, 0);
    lv_obj_set_style_text_align(*value_label, LV_TEXT_ALIGN_RIGHT, 0);
    /* Der Wert wird mit lv_label_set_text() kopiert, nicht gebunden. */
    lv_label_set_long_mode(*value_label, LV_LABEL_LONG_DOT);
    return row;
}

/* Zeile "Label ... Auswahl der Wertetexte" (Rezept ui_choice). */
static void ui_choice_row(lv_obj_t *parent, meta_id_t id, ui_output_t *out)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_t *name = lv_label_create(row);

    lv_obj_set_width(row, LV_PCT(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(row, 0, 0);
    lv_obj_set_style_pad_column(row, 8, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_scroll_dir(row, LV_DIR_NONE);
    lv_obj_set_scrollbar_mode(row, LV_SCROLLBAR_MODE_OFF);

    lv_obj_set_flex_grow(name, 1);
    lv_obj_set_height(name, lv_font_get_line_height(&ui_font_16));
    lv_obj_set_style_text_font(name, &ui_font_16, 0);
    lv_label_set_long_mode(name, LV_LABEL_LONG_DOT); /* vor meta_lvgl_label() */
    meta_lvgl_label(name, id, META_TEXT_LABEL);

    out->dropdown = NULL;
    if (meta_value_count(id) == 0u) {
        return; /* kein Bedienelement ohne Wertetexte */
    }
    out->dropdown = lv_dropdown_create(row);
    lv_obj_set_size(out->dropdown, 120, 36);
    lv_obj_set_style_text_font(out->dropdown, &ui_font_16, 0);
    meta_lvgl_dropdown(out->dropdown, id, 0);
    lv_obj_add_event_cb(out->dropdown, out_choice_cb, LV_EVENT_VALUE_CHANGED, out);
}

/* Tooltip, falls fuer den Eintrag vorhanden (Rezept ui_help). */
static void ui_help_label(lv_obj_t *parent, meta_id_t id)
{
    lv_obj_t *help;

    if (meta_text(id, META_TEXT_TOOLTIP) == NULL) {
        return;
    }
    help = lv_label_create(parent);
    lv_obj_set_width(help, LV_PCT(100));
    lv_obj_set_style_text_font(help, &ui_font_16, 0);
    lv_obj_set_style_text_color(help, lv_color_hex(UI_BRAND_MUTED_HEX), 0);
    lv_label_set_long_mode(help, LV_LABEL_LONG_WRAP); /* vor meta_lvgl_label() */
    meta_lvgl_label(help, id, META_TEXT_TOOLTIP);
}

static lv_obj_t *ui_button(lv_obj_t *parent, const char *text, lv_event_cb_t cb, meta_id_t id)
{
    lv_obj_t *button = lv_button_create(parent);
    lv_obj_t *label;

    lv_obj_set_size(button, 44, 40);
    lv_obj_set_style_radius(button, 6, 0);
    lv_obj_add_event_cb(button, cb, LV_EVENT_CLICKED, (void *)(uintptr_t)id);

    label = lv_label_create(button);
    lv_obj_set_style_text_font(label, &ui_font_22, 0);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    return button;
}

/* Sollwert-Zeile mit Tasten -/+ (eine angezeigte Einheit je Tastendruck). */
static void ui_setpoint_row(lv_obj_t *parent)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_t *name = lv_label_create(row);

    lv_obj_set_width(row, LV_PCT(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(row, 0, 0);
    lv_obj_set_style_pad_column(row, 6, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_scroll_dir(row, LV_DIR_NONE);
    lv_obj_set_scrollbar_mode(row, LV_SCROLLBAR_MODE_OFF);

    lv_obj_set_flex_grow(name, 1);
    lv_obj_set_height(name, lv_font_get_line_height(&ui_font_16));
    lv_obj_set_style_text_font(name, &ui_font_16, 0);
    lv_label_set_long_mode(name, LV_LABEL_LONG_DOT); /* vor meta_lvgl_label() */
    meta_lvgl_label(name, META_H2101, META_TEXT_LABEL);

    lbl_setpoint = lv_label_create(row);
    lv_obj_set_width(lbl_setpoint, 90);
    lv_obj_set_height(lbl_setpoint, lv_font_get_line_height(&ui_font_16));
    lv_obj_set_style_text_font(lbl_setpoint, &ui_font_16, 0);
    lv_obj_set_style_text_align(lbl_setpoint, LV_TEXT_ALIGN_RIGHT, 0);
    lv_label_set_long_mode(lbl_setpoint, LV_LABEL_LONG_DOT);

    (void)ui_button(row, "-", setpoint_dec_cb, META_H2101);
    (void)ui_button(row, "+", setpoint_inc_cb, META_H2101);
}

/* Sprachenliste (Rezept ui_language_list). */
static void ui_language_list(lv_obj_t *dropdown)
{
    int lang;

    lv_dropdown_clear_options(dropdown);
    for (lang = 0; lang < META_LANG_COUNT; lang++) {
        lv_dropdown_add_option(dropdown, meta_language_code((meta_lang_t)lang), LV_DROPDOWN_POS_LAST);
    }
    lv_dropdown_set_selected(dropdown, (uint32_t)meta_get_language());
}

/* Zeilen aus Objektverzeichnis-Adressen (Rezept ui_param_list). */
static void ui_param_list(lv_obj_t *parent, ui_param_t *list, size_t count)
{
    size_t i;

    for (i = 0; i < count; i++) {
        meta_id_t id = meta_find(list[i].index, list[i].sub);
        list[i].id = id;
        list[i].value = NULL;
        list[i].valid = false;
        if (meta_text(id, META_TEXT_LABEL) != NULL) { /* NULL auch fuer META_ID_NONE */
            ui_value_row(parent, id, &list[i].value);
        }
    }
}

void ui_init(void)
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_t *header;
    lv_obj_t *brand;
    lv_obj_t *content;
    lv_obj_t *group;
    uint8_t i;

    last_language = meta_get_language();
    last_status[0] = '\0';
    last_name[0] = '\0';

    for (i = 0; i < UI_OUT_COUNT; i++) {
        outputs[i].id = output_ids[i];
        outputs[i].idx = i;
        outputs[i].dropdown = NULL;
    }
    for (i = 0; i < UI_AIN_COUNT; i++) {
        lbl_ain[i] = NULL;
        last_ain[i] = 0;
        valid_ain[i] = false;
    }
    for (i = 0; i < UI_DIN_COUNT; i++) {
        lbl_din[i] = NULL;
        last_din[i] = 0;
        valid_din[i] = false;
    }
    lbl_temp = NULL;
    last_temp = 0;
    valid_temp = false;
    lbl_setpoint = NULL;
    last_setpoint = 0;
    valid_setpoint = false;
    lbl_name = NULL;

    /* Bildschirm: Kopfzeile oben, scrollbarer Inhalt darunter */
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_set_style_pad_row(screen, 0, 0);
    lv_obj_set_style_bg_color(screen, lv_color_hex(UI_BRAND_BG_HEX), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_scroll_dir(screen, LV_DIR_NONE);
    lv_obj_set_scrollbar_mode(screen, LV_SCROLLBAR_MODE_OFF);

    header = lv_obj_create(screen);
    lv_obj_set_width(header, LV_PCT(100));
    lv_obj_set_height(header, 48);
    lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(header, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(header, 6, 0);
    lv_obj_set_style_pad_left(header, 10, 0);
    lv_obj_set_style_pad_right(header, 10, 0);
    lv_obj_set_style_pad_column(header, 8, 0);
    lv_obj_set_style_bg_color(header, lv_color_hex(UI_BRAND_PRIMARY_HEX), 0);
    lv_obj_set_style_bg_opa(header, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(header, 0, 0);
    lv_obj_set_style_border_width(header, 0, 0);
    lv_obj_set_scroll_dir(header, LV_DIR_NONE);
    lv_obj_set_scrollbar_mode(header, LV_SCROLLBAR_MODE_OFF);

    /* Wortmarke (Text, keine Bilddatei) */
    brand = lv_label_create(header);
    lv_label_set_text(brand, "protronic");
    lv_obj_set_style_text_font(brand, &ui_font_22, 0);
    lv_obj_set_style_text_color(brand, lv_color_hex(UI_BRAND_ON_PRIMARY_HEX), 0);

    /* CANopen-Status: NMT-Zustand, Node-ID, Bitrate, Busfehler */
    lbl_status = lv_label_create(header);
    lv_obj_set_flex_grow(lbl_status, 1);
    lv_obj_set_style_text_font(lbl_status, &ui_font_16, 0);
    lv_obj_set_style_text_color(lbl_status, lv_color_hex(UI_BRAND_ON_PRIMARY_HEX), 0);
    lv_obj_set_style_text_align(lbl_status, LV_TEXT_ALIGN_RIGHT, 0);
    lv_label_set_long_mode(lbl_status, LV_LABEL_LONG_CLIP);

    /* Sprachauswahl: Codes "de", "en" aus meta.c */
    dd_language = lv_dropdown_create(header);
    lv_obj_set_size(dd_language, 84, 36);
    lv_obj_set_style_text_font(dd_language, &ui_font_16, 0);
    ui_language_list(dd_language);
    lv_obj_add_event_cb(dd_language, language_cb, LV_EVENT_VALUE_CHANGED, NULL);

    content = lv_obj_create(screen);
    lv_obj_set_width(content, LV_PCT(100));
    lv_obj_set_flex_grow(content, 1);
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(content, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(content, 8, 0);
    lv_obj_set_style_pad_row(content, 10, 0);
    lv_obj_set_style_bg_color(content, lv_color_hex(UI_BRAND_BG_HEX), 0);
    lv_obj_set_style_bg_opa(content, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(content, 0, 0);
    lv_obj_set_style_radius(content, 0, 0);
    lv_obj_set_scroll_dir(content, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(content, LV_SCROLLBAR_MODE_ACTIVE);

    /* Digitale Ausgaenge 0x2000:01..04 als Auswahl der Wertetexte */
    group = ui_group(content);
    ui_group_title(group, 0x2000u);
    for (i = 0; i < UI_OUT_COUNT; i++) {
        ui_choice_row(group, outputs[i].id, &outputs[i]);
    }

    /* Analoge Eingaenge 0x2001:01..04 */
    group = ui_group(content);
    ui_group_title(group, 0x2001u);
    for (i = 0; i < UI_AIN_COUNT; i++) {
        ui_value_row(group, ain_ids[i], &lbl_ain[i]);
    }

    /* Digitale Eingaenge 0x2003:01..04 */
    group = ui_group(content);
    ui_group_title(group, 0x2003u);
    for (i = 0; i < UI_DIN_COUNT; i++) {
        ui_value_row(group, din_ids[i], &lbl_din[i]);
    }

    /* Temperatur 0x2100 (REAL32) mit Tooltip, Sollwert 0x2101 mit Tasten */
    group = ui_group(content);
    ui_value_row(group, META_H2100, &lbl_temp);
    ui_help_label(group, META_H2100);
    ui_setpoint_row(group);

    /* Weitere Parameter: Ausgangsmaske 0x2002, Filterzeit 0x2103, Name 0x2102 */
    group = ui_group(content);
    ui_param_list(group, params, UI_PARAM_COUNT);
    ui_value_row(group, META_H2102, &lbl_name);

    status_update();
}

/* --- Zyklische Aktualisierung ----------------------------------------- */

void ui_update(void)
{
    bool out_val[UI_OUT_COUNT];
    int16_t ain_val[UI_AIN_COUNT];
    bool din_val[UI_DIN_COUNT];
    float temp_val;
    int16_t setpoint_val;
    uint8_t mask_val;
    uint16_t filter_val;
    char name_raw[8];
    char name[9];
    bool language_changed;
    uint8_t i;

    /* Rohwerte kurz unter Sperre kopieren, dann erst LVGL aufrufen. */
    app_canopen_od_lock();
    for (i = 0; i < UI_OUT_COUNT; i++) {
        out_val[i] = (OD_RAM.x2000_digitaleAusgaenge[i] != 0);
        ain_val[i] = OD_RAM.x2001_analogeEingaenge[i];
        din_val[i] = (OD_RAM.x2003_digitaleEingaenge[i] != 0);
    }
    temp_val = OD_RAM.x2100_temperatur;
    setpoint_val = OD_RAM.x2101_sollwert;
    mask_val = OD_RAM.x2002_digitaleAusgaengeMaske;
    filter_val = OD_PERSIST_COMM.x2103_filterzeitMs;
    for (i = 0; i < 8u; i++) {
        name_raw[i] = OD_PERSIST_COMM.x2102_geraetename[i];
    }
    app_canopen_od_unlock();

    memcpy(name, name_raw, sizeof name_raw);
    name[8] = '\0';

    language_changed = (meta_get_language() != last_language);
    last_language = meta_get_language();

    status_update();

    /* Ausgaenge vom Master (RPDO) nachfuehren; offenes Auswahlfeld nicht stoeren.
     * lv_dropdown_set_selected() loest kein LV_EVENT_VALUE_CHANGED aus. */
    for (i = 0; i < UI_OUT_COUNT; i++) {
        int32_t target = out_val[i] ? 1 : 0;
        lv_obj_t *dropdown = outputs[i].dropdown;

        if (dropdown != NULL && !lv_dropdown_is_open(dropdown)) {
            int32_t current;
            if (!meta_lvgl_dropdown_value(dropdown, outputs[i].id, &current) || current != target) {
                choice_select(dropdown, outputs[i].id, target);
            }
        }
    }

    for (i = 0; i < UI_AIN_COUNT; i++) {
        if (lbl_ain[i] != NULL) {
            value_update(lbl_ain[i], ain_ids[i], (int32_t)ain_val[i],
                         &last_ain[i], &valid_ain[i], language_changed);
        }
    }
    for (i = 0; i < UI_DIN_COUNT; i++) {
        if (lbl_din[i] != NULL) {
            value_update(lbl_din[i], din_ids[i], din_val[i] ? 1 : 0,
                         &last_din[i], &valid_din[i], language_changed);
        }
    }
    if (lbl_temp != NULL) {
        value_update(lbl_temp, META_H2100, raw_from_display(META_H2100, temp_val),
                     &last_temp, &valid_temp, language_changed);
    }
    if (lbl_setpoint != NULL) {
        value_update(lbl_setpoint, META_H2101, (int32_t)setpoint_val,
                     &last_setpoint, &valid_setpoint, language_changed);
    }
    for (i = 0; i < UI_PARAM_COUNT; i++) {
        int32_t raw;

        if (params[i].value == NULL) {
            continue;
        }
        switch (params[i].index) {
        case 0x2002u:
            raw = (int32_t)mask_val;
            break;
        case 0x2103u:
            raw = (int32_t)filter_val;
            break;
        default:
            continue;
        }
        value_update(params[i].value, params[i].id, raw,
                     &params[i].last, &params[i].valid, language_changed);
    }

    /* Geraetename ist ein Wert (String), kein Meta-Text. */
    if (lbl_name != NULL && strcmp(name, last_name) != 0) {
        lv_label_set_text(lbl_name, name);
        memcpy(last_name, name, sizeof last_name);
    }
}
