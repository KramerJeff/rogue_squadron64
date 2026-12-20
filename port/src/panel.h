#ifndef RS64_PORT_PANEL_H
#define RS64_PORT_PANEL_H

#include "input/input.h"
#include "settings.h"

#define RS64_PANEL_LINES (RS64_SET_COUNT + 3)
#define RS64_PANEL_COLUMNS 28
#define RS64_PANEL_MARGIN 4
#define RS64_PANEL_W (RS64_PANEL_COLUMNS * 6 - 1 + 2 * RS64_PANEL_MARGIN)
#define RS64_PANEL_H (RS64_PANEL_LINES * 9 - 2 + 2 * RS64_PANEL_MARGIN)

void rs64_panel_input(const RS64InputState *in);
int rs64_panel_open(void);
int rs64_panel_swallowing(void);
int rs64_panel_selected(void);
void rs64_panel_lines(char lines[RS64_PANEL_LINES][RS64_PANEL_COLUMNS + 1]);
int rs64_panel_height(void);
void rs64_panel_render(unsigned char *rgba);
void rs64_panel_place(int w, int h, int *x, int *y, int *pw, int *ph);
void rs64_panel_draw(int w, int h);
void rs64_panel_set_hidden(Rs64Setting s, int hidden);

#endif
