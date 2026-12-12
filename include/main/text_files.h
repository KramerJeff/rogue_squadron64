#ifndef MAIN_TEXT_FILES_H
#define MAIN_TEXT_FILES_H

#include "PR/ultratypes.h"

enum Language {
    LANGUAGE_EN, // English
    LANGUAGE_DE, // German
    LANGUAGE_FR, // French
    LANGUAGE_IT, // Italian
    LANGUAGE_ES, // Spanish
    NUM_LANGUAGES,
};

s32   loadTxtFile(char *, u8);
void  loadGameOrFrontTxtFile(char *);
char *getGameOrFrontText(s32 textId);
void  freeTxtFile(void);
void  loadVoiceTxtFile(char *);
void  getVoiceText(s32);
char *getVoiceTxtStringPtr(u16 textId);

#endif
