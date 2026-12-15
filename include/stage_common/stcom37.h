#ifndef STCOM37_H
#define STCOM37_H

#include "common.h"
#include "stage_common/rock_neo.h"

// A 0x3C0-byte work slot (freed through ROCK_NEO's func_80031824): only the fields used here.
typedef struct
{
    uint8 be_flag;          // 00
    uint8 work_id;          // 01
    uint8 id;               // 02
    uint8 type;             // 03
    uint8 reserved04[4];    // 04
    uint8 routine_0;        // 08
    uint8 routine_1;        // 09
    uint8 routine_2;        // 0A
    uint8 routine_3;        // 0B
    uint8 work_0;           // 0C
    uint8 work_1;           // 0D
    uint8 work_2;           // 0E
    uint8 work_3;           // 0F
    uint8 reserved10[0x97]; // 10
    sint8 flags_A7;         // A7: sign bit set at the end of an animation
    uint8 reservedA8[4];    // A8
    uint8 anim_AC;          // AC
} STCOM37_WORK;

#endif // STCOM37_H
