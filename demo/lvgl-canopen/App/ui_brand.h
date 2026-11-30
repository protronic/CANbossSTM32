/**
 * Markenfarben der Demo-Oberflaeche (CANboss / Demo-IO).
 *
 * PLATZHALTER: Im Repository liegen keine offiziellen Protronic-Farbwerte und
 * keine Logo-Datei. Die Werte unten sind ein neutrales dunkles Blau/Grau und
 * sind durch die echten Protronic-Werte zu ersetzen. Die Wortmarke steht als
 * Text in ui.c, damit keine Bilddatei noetig ist.
 *
 * Angabe als 0xRRGGBB; in LVGL mit lv_color_hex() umwandeln.
 */
#ifndef UI_BRAND_H
#define UI_BRAND_H

#define UI_BRAND_PRIMARY_HEX     0x1F3A5Fu /**< Kopfzeile */
#define UI_BRAND_ACCENT_HEX      0x2E6DA4u /**< Gruppentitel */
#define UI_BRAND_TEXT_HEX        0x20262Eu /**< Fliesstext */
#define UI_BRAND_MUTED_HEX       0x5A6572u /**< Hilfetexte */
#define UI_BRAND_BG_HEX          0xEEF1F5u /**< Seitenhintergrund */
#define UI_BRAND_CARD_HEX        0xFFFFFFu /**< Gruppenkarten */
#define UI_BRAND_ON_PRIMARY_HEX  0xFFFFFFu /**< Text auf der Kopfzeile */

#endif /* UI_BRAND_H */
