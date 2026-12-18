# Renderer debug shapes and the replication encoders, 2026-11-19

| Original address | Client entry point | Engine implementation |
| --- | --- | --- |
| `0x14007DDF0` | `sr_renderer_draw_wire_box` | `renderer_boxes.c`: two-corner white box |
| `0x14008D280` | `sub_14008D280` | `renderer_boxes.c`: corner + three sizes, coloured |
| `0x14008D560` | `sub_14008D560` | `renderer_boxes.c`: corner + one size, coloured |
| `0x140125670` | `sub_140125670` | `model_draw.c`: indexed mesh at a position, scaled |
| `0x140125860` | `sub_140125860` | `model_draw.c`: indexed mesh, positioned and turned |
| `0x140105BD0` | `sub_140105BD0` | `net_replication_encode.c`: distance priority |
| `0x14010E6C0` | `sub_14010E6C0` | `net_replication_encode.c`: 4-bit / 9-bit / full delta |
| `0x14010E9B0` | `sub_14010E9B0` | `net_replication_encode.c`: adaptive delta |
| `0x140038130` | `sr_world_grid_alloc_cell_block` | `world_grid.c`: a cell's block allocation |

## Fixed while wiring

The existing `net_replication_encode_delta` port sent every delta outside
[-8, 7] as a 9-bit delta. The original (0x14010E854..E85F) checks
`delta + 256 > 0x1FF` and sends deltas outside [-256, 255] as the full
value, marker 11. The new `netencode` suite showed the difference on its
first run; the port now matches.

The engine ports for 0x140105BD0, 0x14010E6C0, 0x14010E9B0 and 0x140038130
were already in the tree but never wired, and the first three had no suite.
0x140106160 (`net_replication_peer_catchup`) is still not wired: it has no
suite yet.

## Native behaviour kept

- The two-corner box rings at near/far z, the sized boxes at near/far y; each
  far coordinate is `size + corner` (operand order of the original's addss).
- Both indexed draws end with the model reset to the identity, like
  `model_draw_at`. The unturned one builds its model without
  `camera_set_model` in the original; without a turn the matrices come out
  identical.
- The distance priority suite keeps distances non-negative and non-NaN: a
  negative base sends the CRT `pow` down its error path into imports the
  harness does not bind. Callers only pass lengths.

## Verification

```
python tools/native-compare/run.py netencode wireboxes modeldraw gridchunk
python tools/native-compare/run.py netencode wireboxes modeldraw gridchunk --client-wrappers
python tools/native-compare/mutate.py netencode net_replication_encode.c tools/native-compare/netencode.mutations
python tools/native-compare/mutate.py wireboxes renderer_boxes.c tools/native-compare/wireboxes.mutations
python tools/native-compare/mutate.py modeldraw model_draw.c tools/native-compare/modeldraw.mutations
```

All four suites are identical in both modes (netencode over 4,000 cases).
Mutations: netencode 9/9, wireboxes 7/7, modeldraw 17/17. Every other suite
also passed except the four that fail on clean master too (see
KNOWLEDGE.md). Both builds produce the same `.text`
(`dedb879a2503948954d644652f040011`). Seven launches: no `EXCEPTION` line,
and every run that left the menu kept its physics ticks climbing.
