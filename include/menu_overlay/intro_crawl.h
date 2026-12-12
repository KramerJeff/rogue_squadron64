#ifndef MENU_INTRO_CRAWL_H
#define MENU_INTRO_CRAWL_H

#include "PR/ultratypes.h"
#include "common_types.h"

void selectPostCrawlCraft(u8);
Mat4x3 *setIntroCrawlListenerMtx(f32);
void runMusyXTaskWrapper(u8);
void runIntroCrawl(u8, u8);

#endif