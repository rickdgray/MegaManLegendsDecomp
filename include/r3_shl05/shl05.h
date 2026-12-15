#ifndef SHL05_H
#define SHL05_H

#include "common.h"
#include "shl/shl.h"

// Per-level weapon values in ROCK_NEO.EXE (8-byte records).
typedef struct
{
    sint16 flags_0; // 00
    sint16 value_2; // 02
    sint16 speed_4; // 04
    sint16 value_6; // 06
} SHL05_LEVEL;

// Sprite scales, cycled by routine_1.
typedef struct
{
    sint32 scale_96;
    sint32 scale_97;
} SHL05_SCALE;

// An effect slot carrying a copy of the shot's sprite.
typedef struct
{
    sint8 be_flag; // 00
    uint8 work_id;
    uint8 id;            // 02
    uint8 type;          // 03
    uint8 reserved04[4]; // 04
    uint8 routine_0;     // 08
    uint8 routine_1;     // 09
    uint8 routine_2;     // 0A
    uint8 routine_3;     // 0B
    uint8 work_0;        // 0C
    uint8 work_1;        // 0D
    uint8 work_2;        // 0E
    uint8 work_3;        // 0F
    uint8 reserved10[4]; // 10
    SHL_SPRITE spr;      // 14
} SHL05_FX;

extern SHL05_LEVEL D_80089C6C[];

extern SHL_BOX D_800D95B0;
extern SHL05_SCALE D_800D95BC[6];
extern SHL_FUNC D_800D95EC[]; // routine_0 handlers
extern uint32 D_800D9600;     // distance to the player, scaled to 0x80

sint16 func_800D90B0(SHL_WORK *wp);
void func_800D935C(SHL_WORK *wp);
void func_800D9450(SHL_WORK *wp, SHL_FX *fx);
void func_800D94C0(SHL_WORK *wp);
sint32 func_800D9508(SVECTOR *a, SVECTOR *b);
void func_800D9574(SHL_WORK *wp, SHL_FX *fx);

#endif // SHL05_H
