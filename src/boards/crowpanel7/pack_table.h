// Bilal 7 Zoll: Zuordnung der gepackten Schrift- und Bilddaten (tools/pack_assets7.py)
#pragma once
#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    const void **ptr; // dieser Zeiger bekommt die Adresse der entpackten Daten
    unsigned offset;  // Stelle im entpackten Block
    unsigned size;
} pack_slot_t;

extern const pack_slot_t PACK_SLOTS[];
extern const unsigned PACK_SLOT_COUNT;
extern const unsigned PACK_RAW_SIZE;

#ifdef __cplusplus
}
#endif
