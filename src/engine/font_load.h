#ifndef SR_FONT_LOAD_H
#define SR_FONT_LOAD_H
int font_load_bitmap(unsigned index, const char *name, int flags);
void font_load_truetype(unsigned index, const char *name);
#endif
