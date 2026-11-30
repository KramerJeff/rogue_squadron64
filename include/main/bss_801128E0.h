#ifndef BSS_801128E0_H
#define BSS_801128E0_H

#include "PR/os.h"
#include "PR/mbi.h"
#include "PR/ultratypes.h"

// Commented out variables are fake

extern u8          D_main_bss_801143B0[0x2000]; // video thread stack
extern s32         D_main_bss_801163D8[9];      // framebuffer partition addresses (partitionFramebufferMemory)
extern OSMesgQueue D_main_8011A420;
extern u8         *D_main_bss_8011A7D0;
extern u8         *D_main_bss_8011A7D8;
extern OSMesgQueue D_main_bss_8011A800;
extern OSMesgQueue D_main_bss_8011A818;
extern u32         D_main_bss_8011A838;
extern u32         D_main_bss_8011A83C;
extern s16         D_main_bss_8011A848;
extern u8         *D_main_bss_8011A850;
extern u8         *D_main_bss_8011A854;
extern u8          D_main_bss_8011A860[];
extern void      (*D_main_bss_8011A8A4[4])(void);
// nonmatching D_main_bss_8011A8B0, 0x4
extern u16         D_main_bss_8011A8B4;
extern s32         D_main_bss_8011A900;
extern s32         D_main_bss_8011A904;
extern u16         D_main_bss_8011A910;
extern u32         D_main_bss_8011A914;
extern u32         D_main_bss_8011A918;
extern u32         D_main_bss_8011A920;
extern u32         D_main_bss_8011DC4C;
extern Gfx        *D_main_bss_8011DC50;
extern u32         D_main_bss_8011DC54;
extern Gfx        *D_main_bss_8011DC58;
extern s32         D_main_bss_80128E90;
extern s32         D_main_bss_80128E94;
extern OSViMode    D_main_bss_80128D50[4];   // the four VI modes swapBufferWithViMode chooses from
extern OSMesgQueue D_main_bss_80128D10;
// D_main_bss_80128C90 (the current VI mode) is declared in main/1A410.c
extern OSMesgQueue D_main_bss_80128CF0;
extern volatile u8 D_main_bss_80128D2C;      // VI field being shown (osViGetCurrentField)
extern u32         D_main_bss_80128D34;
// 0x80128E98..0x80128ED7 is the frame buffer arbiter, declared in main/1A410.c
extern s32         D_main_bss_80128ED8;
extern u32         D_main_bss_80128EDC;
extern u32         D_main_bss_80128EE0;

#endif
