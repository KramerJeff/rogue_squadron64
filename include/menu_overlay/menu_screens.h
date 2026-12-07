#ifndef MENU_MENU_SCREENS_H
#define MENU_MENU_SCREENS_H

#include "PR/ultratypes.h"

struct some_biography_thing {
    u16   nameTextId;   /* 0x00 */
    u16   unk02;    /* 0x02 */
    char *imageName;    /* 0x04 */
    u16   imageWidth;   /* 0x08 */
    u16   imageHeight;  /* 0x0A */
    u16   imageX;       /* 0x0C */
    u16   imageY;       /* 0x0E */
    u16   nameX;        /* 0x10 */
    u16   bioTextId;    /* 0x12 */
    s16   indent;       /* 0x14: text indent beside the picture */
    u16   indentEndY;   /* 0x16: y where the text stops indenting */
    u16   voiceLineIds[6]; /* 0x18: 0xFFFF-terminated */
}; // size 0x24

void  loadLogoAndPilotHead(void);
void  updateSaveSlotImages(u8, char*, f32);
void  placeSaveSlotCarousel(f32);
void  showAccountMedalCounts(u8*);
void  loadRogueLogoModels(u8, u8);
void  createEmblemShadowSprites(u8);
void  tickMenuOptionEntry(u8);
char *getPlayerRankString(s32);
void  shutdownMenuMessagingAndSpeech(u8);
void  preloadMenuMusicSetA(void);
void  getControllerSettingsTitle(char*);
void  loadHelmetModel(void);
void  applyMenuCheatCode(char*);
s16   getBiographyLineIndent(s16);
void  setResultsTextAlpha(f32, f32);
void  scaleEmblemShadowSprite(f32, u8);
void  setMedalCountTextAlpha(f32);
void  queueSaveSlotImage(u8, char*);
void  shutdownSongAssetLoadWorker(void);
void  initSongAssetLoadWorker(u8);
void  tickSongAssetLoadWorker(OSId*);

void runCreditsScreen(s32 unused);  /* callers pass 0 */
void runLegalScreen(s32 unused); /* callers pass 0 */
struct mission_stats;
void runMainMenu(u8 port, u8 flags);
void runMissionResultsScreen(u8 port, struct mission_stats *stats, u8 level, u8 result);
void runConcertHallScreen(u8 port);

#endif