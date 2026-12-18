#include "asset_stream.h"
#include <stdint.h>
#include <string.h>

extern size_t fread_sr(void *, size_t, size_t, FILE *);
/* The client name is misleading. This is the writer used by screenshots too. */
extern size_t asset_write(const void *, size_t, size_t, FILE *) __asm__("crt_fread");

typedef struct AssetStream {
    FILE *file;
    int saving;
} AssetStream;

static void transfer(AssetStream io, void *data, size_t size, size_t count)
{
    if (io.saving)
        asset_write(data, size, count, io.file);
    else
        fread_sr(data, size, count, io.file);
}

static int version_one(AssetStream io)
{
    int version = 1;
    transfer(io, &version, 4, 1);
    return io.saving || version == 1;
}

/* 0x140029800. Each group reserves 64 records in memory. */
int asset_transfer_items(char *asset, FILE *stream, int saving)
{
    AssetStream io = {stream, saving};
    if (!version_one(io))
        return 0;
    int *groups = (int *)(asset + 47352508);
    transfer(io, groups, 4, 1);
    for (int i = 0; i < *groups; ++i) {
        char *group = asset + 47352512 + 1028LL*i;
        transfer(io, group, 4, 1);
        for (int j = 0; j < *(int *)group; ++j) {
            char *record = group + 4 + 16LL*j;
            transfer(io, record, 4, 3);
            transfer(io, record + 12, 4, 1);
        }
    }
    return 1;
}

/* 0x140196D60. The file stores only the occupied span of each 64 by 64 layer. */
int asset_transfer(char *asset, FILE *stream, int saving)
{
    static const int defaults[] = {24, 24, 4, 4, 0, 4};
    static const int tables[] = {47187628, 47208112, 47277748, 47282872};
    static const int field_order[] = {4, 8, 0, 12, 16, 20};
    AssetStream io = {stream, saving};
    if (!stream)
        return 0;
    int *dimensions = (int *)(asset + 64);
    if (!saving)
        memcpy(dimensions, defaults, sizeof defaults);
    if (!version_one(io))
        return 0;
    transfer(io, asset, 1, 64);
    for (int i = 0; i < 6; ++i)
        transfer(io, dimensions+i, 4, 1);
    for (int i = 0; i < 4; ++i) {
        char *table = asset + tables[i];
        transfer(io, table, 4, 1);
        for (int j = 0; j < *(int *)table; ++j)
            transfer(io, table + 4 + 64LL*j, 1, 64);
    }
    for (int z = 0; z < dimensions[2]; ++z)
        for (int y = 0; y <= dimensions[1]; ++y)
            for (int x = 0; x <= dimensions[0]; ++x) {
                char *cell = asset + 88 + 60LL*(x + 64LL*(y + 64LL*z));
                for (int i = 0; i < 6; ++i)
                    transfer(io, cell + field_order[i], 4, 1);
                for (int offset = 24; offset < 56; offset += 2)
                    transfer(io, cell + offset, 2, 1);
                transfer(io, cell + 56, 4, 1);
            }
    /* A bad nested version does not invalidate the outer record. */
    asset_transfer_items(asset, stream, saving);
    return 1;
}
