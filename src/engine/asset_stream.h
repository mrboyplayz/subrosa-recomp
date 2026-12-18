#ifndef SR_ASSET_STREAM_H
#define SR_ASSET_STREAM_H
#include <stdio.h>

int asset_transfer_items(char *asset, FILE *stream, int saving);
int asset_transfer(char *asset, FILE *stream, int saving);
#endif
