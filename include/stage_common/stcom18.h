#ifndef STCOM18_H
#define STCOM18_H

#include "common.h"
#include "stage_common/rock_neo.h"

// A frame's sprite bytes (value_E, value_F) in stcom18_D_0000 and stcom18_D_000C.
typedef struct
{
    uint8 a;
    uint8 b;
} STCOM18_PAIR;

// The 0x10C-byte work slot of a flame (freed through ROCK_NEO's Close_SHL_WORK).
typedef struct
{
    uint8 be_flag;                          // 00
    uint8 work_id;                          // 01
    uint8 id;                               // 02
    uint8 type;                             // 03
    uint8 reserved04[4];                    // 04
    uint8 routine_0;                        // 08
    uint8 routine_1;                        // 09
    uint8 routine_2;                        // 0A
    uint8 routine_3;                        // 0B: also a timer: frames left
    uint8 work_0;                           // 0C
    uint8 work_1;                           // 0D
    sint8 kind;                             // 0x0E: the hit block's kind bits (Capcom: work_2)
    uint8 flags;                            // 0x0F (Capcom: work_3)
    void *data_10;                          // 10
    STCOM_SVECTOR position;                 // 14
    STCOM_FIXED_VECTOR position_fixed;      // 1C
    STCOM_SVECTOR position_prev;            // 2C
    STCOM_FIXED_VECTOR position_fixed_prev; // 34
    STCOM_SVECTOR_W velocity;               // 44
    STCOM_SVECTOR accel;                    // 4C
    STCOM_SVECTOR rotation;                 // 54
    STCOM_SVECTOR rotation_prev;            // 5C
    uint8 reserved64[0x14];                 // 64
    uint32 value_78;                        // 78
    uint8 reserved7C[0xC];                  // 7C
    STCOM_SPRITE sprite;                    // 88
    uint32 hit_BC;                          // BC
    uint8 reservedC0[0x4C];                 // C0
} STCOM18_WORK;

typedef void (*STCOM18_FUNC)(STCOM18_WORK *wp);

extern STCOM18_PAIR stcom18_D_0000[6]; // frames (flags_F bit 0 without bit 3)
extern STCOM18_PAIR stcom18_D_000C[6]; // frames (flags_F bits 0 and 3)
extern STCOM18_FUNC stcom18_D_0018[];  // routine_0 handlers (stcom18_func_0000)

// ROCK_NEO.EXE.
void Pos_Shadow_Trans(STCOM_SVECTOR *pos, sint32 a1, sint32 a2, sint32 a3);

void stcom18_func_0534(STCOM18_WORK *wp, STCOM_EFFECT *effect);
void stcom18_func_0574(STCOM18_WORK *wp, STCOM_EFFECT *effect);

#endif // STCOM18_H
