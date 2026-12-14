#include "PR/ultratypes.h"

#include "textures.h"

extern char strFontGlyphTexName[];
char strBlankGlyphTexName[8] = "ZA_fnt";

struct material_entry gFontGlyphMaterialTemplate = {1, 0, 1.0f, 1.0f, 0, 0, {0}, "___"};
struct material_entry gBlankGlyphMaterialTemplate = {1, 0, 1.0f, 1.0f, 0, 0, {0}, ""};
struct texture_entry gFontGlyphTextureTemplate = {{0}, 0, strFontGlyphTexName, 0, 0, 1, 0, 4, {0, 0, 0, 0}};
struct texture_entry gBlankGlyphTextureTemplate = {{0}, 0, strBlankGlyphTexName, 0, 0, 1, 0, 5, {0, 0, 0, 0}};
