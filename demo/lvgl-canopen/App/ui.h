/**
 * Bedienoberflaeche der Demo (LVGL 9). Alle Texte zu Objektverzeichniseintraegen
 * kommen aus od/meta.c, siehe AGENTS.md.
 */
#ifndef UI_H
#define UI_H

#ifdef __cplusplus
extern "C" {
#endif

/** Baut die Oberflaeche auf. Nach lv_init() und dem Anlegen des Displays aufrufen. */
void ui_init(void);

/** Aktualisiert die angezeigten Werte aus dem Objektverzeichnis. Zyklisch im LVGL-Kontext aufrufen. */
void ui_update(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_H */
