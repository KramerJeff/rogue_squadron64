#include "main/musyx_synth.c"

#include <stdio.h>

static int failures;
static int released_voice = -1;

void musyxStartVoiceRelease(u8 voice, s32 mode) {
    released_voice = voice;
}

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static struct SynthVoice *voice_in_slot(int slot) {
    struct SynthVoice *v = &synthVoice[slot];
    v->id = (0x12 << 16) | (0x3C << 8) | slot;
    v->volume = 0x007F1234;
    v->panning = 0x00401234;
    return v;
}

static void views_read_the_slot_from_the_id(void) {
    struct SynthVoice *v = voice_in_slot(5);
    check(((struct UnkWaitVoice *)v)->idSlot == 5, "views_read_the_slot_from_the_id: UnkWaitVoice");
    check(((struct UnkSoundMacroVoice *)v)->idSlot == 5, "views_read_the_slot_from_the_id: UnkSoundMacroVoice");
    check(((struct UnkSampleVoice *)v)->idSlot == 5, "views_read_the_slot_from_the_id: UnkSampleVoice");
    check(((struct UnkAdsrVoice *)v)->idSlot == 5, "views_read_the_slot_from_the_id: UnkAdsrVoice");
    check(((struct UnkChannelVoice *)v)->idSlot == 5, "views_read_the_slot_from_the_id: UnkChannelVoice");
}

static void views_read_the_integer_volume_and_pan(void) {
    struct SynthVoice *v = voice_in_slot(6);
    check(((struct UnkSynthVoice *)v)->volumeHi == 0x7F, "views_read_the_integer_volume_and_pan: UnkSynthVoice volume");
    check(((struct UnkSampleVoice *)v)->volumeHi == 0x7F, "views_read_the_integer_volume_and_pan: UnkSampleVoice volume");
    check(((struct UnkKeyOnVoice *)v)->volumeInt == 0x7F, "views_read_the_integer_volume_and_pan: UnkKeyOnVoice volume");
    check(((struct UnkKeyOnVoice *)v)->panningInt == 0x40, "views_read_the_integer_volume_and_pan: UnkKeyOnVoice pan");
}

static void views_keep_their_other_fields(void) {
    struct SynthVoice *v = voice_in_slot(7);
    v->pbLowerKeyRange = 3;
    v->pbUpperKeyRange = 4;
    v->midiSet = 9;
    v->track = 2;
    v->orgNote = 0x3C;
    check(((struct UnkSoundMacroVoice *)v)->pbLowerKeyRange == 3, "views_keep_their_other_fields: pbLowerKeyRange");
    check(((struct UnkSoundMacroVoice *)v)->pbUpperKeyRange == 4, "views_keep_their_other_fields: pbUpperKeyRange");
    check(((struct UnkWaitVoice *)v)->midiSet == 9, "views_keep_their_other_fields: midiSet");
    check(((struct UnkKeyOnVoice *)v)->track == 2, "views_keep_their_other_fields: track");
    check(((struct UnkKeyOnVoice *)v)->orgNote == 0x3C, "views_keep_their_other_fields: orgNote");
    check(((struct UnkKeyOnVoice *)v)->id == v->id, "views_keep_their_other_fields: id");
}

static void key_off_releases_its_own_slot(void) {
    struct SynthVoice *v = voice_in_slot(5);
    released_voice = -1;
    mcmdKeyOff((struct UnkSoundMacroVoice *)v);
    check(released_voice == 5, "key_off_releases_its_own_slot");
}

int main(void) {
    views_read_the_slot_from_the_id();
    views_read_the_integer_volume_and_pan();
    views_keep_their_other_fields();
    key_off_releases_its_own_slot();
    if (failures != 0) {
        return 1;
    }
    printf("test_game_musyx_views: ok\n");
    return 0;
}
