# GPU buffer streams, 2026-11-20

| Original address | Client entry point | Engine implementation |
| --- | --- | --- |
| `0x14011E090` | `sub_14011E090` | `gpu_buffers.c`: draw four meshes from a block record |
| `0x140193FE0` | `sub_140193FE0` | `gpu_buffers.c`: append a range to a mesh stream |
| `0x1401941F0` | `sub_1401941F0` | `gpu_buffers.c`: release a range and compact the stream |

The page header is `target`, an unused word, `page_count`, `stride`,
`entry_limit`, `used_bytes`, `used_entries`, then 1022 entries and four bytes
of padding. Each entry is `{offset, size, mesh}`. The page stride is `0x3008`.
The vertex pages begin at `0x189F0EF80`; the element pages begin at
`0x18DCF9020`. Allocations have a 24-byte stride.

The GL target, page count, stride and entry limit come from page 0 for the
whole channel. Later pages store their own used bytes, used entries and
entries. Reading the target from a later page passed zero to OpenGL during
uploads and compaction, which left portions of the Practice map missing.
The fixture forces uploads and both compaction paths on page 1 with the
unused target word cleared.

The release paths preserve the original's two compaction forms. The
per-entry form copies each following entry separately. The batched form reads
from the first following entry, writes at the removed entry's old offset, and
assigns accumulated byte offsets to the compacted entries.

## Verification

```
python tools/native-compare/run.py gpubuffers --cases 4000
python tools/native-compare/run.py gpubuffers --cases 4000 --client-wrappers
python tools/native-compare/mutate.py gpubuffers gpu_buffers.c tools/native-compare/gpubuffers.mutations --cases 400
```

All three runs pass: 29,637 identical output lines in each comparison mode,
and 12/12 mutations detected. The full suite passes except the four failures
already present on clean master (`audiomixer1`, `cosblend`, `costest`,
`rotencode`).
