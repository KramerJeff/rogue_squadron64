#ifndef BSS_80138920_H
#define BSS_80138920_H

#include "PR/os.h"
#include "common_types.h"
#include "hmp.h"

extern s32  D_main_bss_80137CFC;
extern OSId D_main_bss_80138920;

extern struct hmp_context D_main_bss_80136DC0; /* the level's HMP terrain header */
extern struct rgba D_main_bss_80136E18;

struct GridCellNode;
extern void *D_main_bss_80136E08;
extern void *D_main_bss_80137A54;
extern struct GridCellNode *D_main_bss_80137A5C;
extern void *D_main_bss_80137A68[2];

#endif
