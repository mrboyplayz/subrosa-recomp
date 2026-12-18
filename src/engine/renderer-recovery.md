# Renderer recovery

The [routine inventory](routine-inventory.tsv) records all 1,119 game routines
from the checkout by original virtual address. Each row gives the client module,
client symbol, current implementation status and, for engine wrappers, the
engine function. The inventory covers the main renderer, related routines such as
HUD and client startup, and the remaining game modules. It excludes the 3,110
statically linked runtime and stb routines.

The scope column combines existing module ownership with render calls and
identified renderer routines elsewhere in the client. Renderer roles in the
inventory describe observed behavior. A broad label on an unported routine can
still need a more precise contract. The implementation status follows
`scripts/progress.py`. A row marked `decompiled` still needs a readable port.
An `engine-wrapper` row says how the routine is wired in this checkout.
All **162 renderer routines** and **82 render-support routines** use engine
wrappers. The coverage audit expanded the initial 141-routine renderer inventory.
The project total is **571 of 1,119** game routines.

## Original renderer inventory

The table maps the final 33 ports to their native comparison suites.
Each suite ran against the installed executable, first with the engine
implementation and then with the extracted client wrapper. Both modes
produced the same output as the executable for 1,000 cases per suite
(1,300 for atlas packing).

| Comparison | Original addresses | Output SHA-256 prefix |
| --- | --- | --- |
| sceneworld | 0x1400212E0 | 8fb8cc8709c4299f |
| renderpaths | 0x140022DF0 | 848b8e776d64a4d9 |
| followview | 0x14002FA00 | fa4c108e5ab126ea |
| atlaspacking | 0x140068FC0 | 61c801163b04e3b2 |
| renderlines3d | 0x14007E2A0 | 7ce2250acd3f543b |
| editorgrid | 0x14008D800 | c0e499a4113a99a1 |
| speechlabels | 0x140092370 | 05cada52743a8847 |
| voiceindicators | 0x140092D70 | ad719e7498b90688 |
| sceneinterpolation | 0x1400932D0 | a3ea86780c35f439 |
| scenepasses | 0x140094A90, 0x140123190 | 1c47681a46577c3b |
| texturearrays | 0x1400990A0, 0x140099DD0 | 2bae491eb224df68 |
| materialpixels | 0x140099730, 0x14009A5F0 | 569ccb92b87a155a |
| generatedtext | 0x14009C040, 0x14009C680, 0x14009CD10, 0x14009D210, 0x14009DA10 | 9795f9362c114bdf |
| terraincoarse | 0x1400D00F0 | 05ae18c1436648e2 |
| terrainselect | 0x1400D26A0 | 8b4a338a209c4f22 |
| charactermesh | 0x1400E8580 | 0641a9cc85522b24 |
| scenedraw | 0x1400FBA50 | 234277dd99090f72 |
| worldstreambuild | 0x14011CC30 | 23f5c008cb3c6673 |
| worldstream | 0x14011E210 | e3910b15bf7072cd |
| worlddebug | 0x14011E9B0 | 997d74368ac26e7d |
| worldframe | 0x14011FD00 | 4137cee456eddf8b |
| practicemapcapture | 0x140124320 | d974a5dc442693bb |
| rendertargets | 0x14013D1B0 | 8cdff99c84996746 |
| renderuploads | 0x1401449C0 | 57524790f48630ad |
| shaderbindings | 0x14014B2A0 | f72433ac9775c4d4 |
| debugspheres | 0x14014CBE0 | de20fdc33644fb31 |

The world-frame fixture records pass order and arguments, OpenGL calls,
mark uploads, camera matrices, label colors and text. It intercepts child
passes so their individual fixtures can check their geometry and state.
The label transform uses the executable's pairwise sum for the model-view
product. The character loader restores the live shoulder anchors at bone
indices 4 and 7, including the 0.1640625 offset along the up axis.

The queue comparison covers initialized texture slots. The original caller
supplies two texture words and leaves two stack words unspecified. The port
zeros those two words. The queue and interpolation comparisons exclude
incidental scratch addresses left in the return register. The adapters
keep their existing client return conventions.

The existing `shadingcube` and `scenequeue` suites also matched in both
modes at 1,000 cases each. Their output SHA-256 prefixes were
`91c1007cdb48428e` and `0860f57e2ba89b56`, respectively.

The 26 suites and the shading cubemap suite detected all 99 deliberate
mutations at 64 cases each. The mutation run reused unchanged compiled
engine objects and rebuilt each modified source independently. The cubemap
clear-color mutation targets the stencil clear sequence to distinguish it
from the character preview's matching clear color.

The full and quick builds produced identical `.text` sections with SHA-256
`682599f544733af56e4ad3bb685ac7e85e4fba64f99952707e4a477fd7e2ca81`.
Three full-build Practice runs on `test2` advanced from 78 to 2,580,
287 to 2,787 and 153 to 2,653 completed physics ticks over at least 40
seconds each. All three logs contained zero exceptions.

The regression sweep passed 168 of 171 suites with 12 cases per suite,
three for `terraininit`, and client wrappers for `teamscreens`. The original
and port processes both crashed in `audiomixer1` and `costest`. The
`rotencode` fixture failed to compile because its data declarations are
missing. These failures also appeared in earlier sweeps.

## Earlier renderer batch

Recovered 33 renderer routines. The address, client module and engine
implementation for each routine are in the inventory. The address groups
below show which comparison exercises each routine.

| Suite | Original addresses | What it compares |
| --- | --- | --- |
| glstartup | 0x140091880, 0x140091BA0, 0x14009E070, 0x1400A6700, 0x14010E030 | Version parsing, capped procedure tables, extension tokens, allocation behavior and WGL resolution |
| renderpaths | 0x140094690, 0x1400D22E0, 0x1400D2C90, 0x1400D3190, 0x14011E730, 0x1401386C0 | Depth and stencil calls, terrain index bytes, base vertices, and skinning transform feedback |
| renderuploads | 0x14004CE30, 0x1400946D0, 0x14009A370, 0x14011C950 | Mesh storage and uploads, CPU mipmap pixels, streamed and placed shadow draws |
| shaderpasses | 0x14004C4E0, 0x140077660, 0x140077710, 0x1401945F0 | Driver log, shader and buffer setup, client texture names, water vertices and uniforms |
| texturepaths | 0x140079840, 0x140079AA0, 0x1400E65F0, 0x1400E7410 | Decoded pixels, row order, file and texture calls, missing materials and anisotropy |
| framegeometry | 0x140122690, 0x140122CA0, 0x140189E80 | Sky camera matrices and vertex uploads, static world draws in four shader modes |
| rendererlight | 0x1400A5890, 0x1400A5D30 | Sky color and ambient and diffuse vectors with varying directions and color coefficients |
| gpupageusage | 0x1400817C0 | GPU allocation bars, rectangle geometry and deterministic colors |
| rendercapture | 0x1400FB4D0 | Back-buffer readback parameters, TGA header and full BGR byte stream |
| blockdraw | 0x14011DA50, 0x14011DDB0 | Surface mark positions, normals and queue bounds, material selection and indexed draw offsets |
| scenedraw | 0x140124AF0 | Sorted model and material submission, per-pass uniforms, camera matrices and buffer reuse |

The OpenGL loader keeps the reported driver version and uses a separate
version capped at 3.3 for procedure loading. Terrain subdivisions use seven
shared index grids and select vertex slices by base vertex. Block material
draws divide the stream byte offsets by their vertex and index widths. Scene
shadow submission draws models in the priority interval before the rest.
The TGA capture writes the header in twelve fields and converts RGBA to BGR.

The original machine code matched the ports and their client wrappers.
The scene comparison treats all NaN encodings as equal while comparing
finite values and signed zeros bit for bit.

| Suite | Cases per mode | Output SHA-256 prefix |
| --- | ---: | --- |
| glstartup | 1,000 | cc779f9a5e99fe1f |
| renderpaths | 1,000 | ff04f8757514e91f |
| renderuploads | 1,000 | 9a7cbb4972f5c032 |
| shaderpasses | 1,000 | f74c70711b3651c5 |
| texturepaths | 1,000 | e78fe4b7f9e94e19 |
| framegeometry | 1,000 | cb7a36857ddf1847 |
| rendererlight | 1,000 | 50986ed182cdc457 |
| gpupageusage | 1,000 | 7cfe5e35937a5137 |
| rendercapture | 96 | a4ae205539a070a0 |
| blockdraw | 1,000 | 10b209562dbaa949 |
| scenedraw | 1,000 | af8acac3d8f2d292 |

The suites detected 35 deliberate mutations. The full and quick builds
produced identical .text sections with SHA-256
49197519fb5f0bf4fe10b8b57cfb0696ebdb33f13024e7474b43048cecf9390c.
The full build ran Practice on the test2 map three times. Completed physics
ticks continued to rise for at least 40 seconds after each selection, with
no EXCEPTION line.

The wider sweep matched in 143 of 147 comparison suites, using client-wrapper
mode for teamscreens and three cases for terraininit. The four existing
failures were audiomixer1, cosblend, costest and rotencode.

## Previous recovery batch

| Address | Engine implementation | Scope of comparison |
| --- | --- | --- |
| `0x14001B6A0` | `render_frame_filter_cubemap` | GL call order, framebuffer and buffer selection, viewport, uploaded vertices and final camera matrices |
| `0x14007E9D0` | `renderer_draw_cylinder_lines` | 164 batch vertices, signed sizes and restored model matrices |
| `0x1400891B0` | `renderer_draw_spiked_circle` | Texture bind, batch state and 64 triangles |
| `0x1400C2DB0` | `gpu_buffer_pools_init` | First and repeated initialization, error handling, page counters and mesh allocations |
| `0x1400D4360` | `render_map_terrain_texture` | Texture record, full scratch image, allocated pixels and mipmap/upload calls |
| `0x1400E3AB0` | `render_display_modes_init` | Duplicate widths, zero heights, SDL mode limit, fallback and return value |
| `0x1401253C0` | `render_frame_draw_item_highlights` | Item eligibility, transformed vertices, texture bind and depth/blend state |
| `0x140187860` | `renderer_draw_tile_block` | Full tile vertex batch and final state |
| `0x140187A40` | `renderer_draw_atlas_text` | Glyph mapping, fixed pen advance and the 1,000-character cap |
| `0x140187C70` | `renderer_draw_layered_text` | Byte-indexed font metrics, color keys and both quads per character |

Two client adapters preserve the existing recompiler calling convention.
The cylinder and stepped-radius marker read their float radius from the low
four bytes of the incoming lane. Their engine implementations take ordinary
`float` parameters.

Cubemap framebuffer names come from `0x183E990C0`. The quad upload uses the
separate GL buffer-name table at `0x183E9B0C0`. The GPU pool initializer clears
the page counters and the first word of each allocation record. The second
word stays intact. For display modes, the SDL buffer includes its pointer-sized
driver field.

## Previous batch verification

The original machine code matched the engine ports and the real client wrappers
in each suite below. The terrain suite uses fewer cases because every case
generates and compares a 1,024 by 1,024 image.

| Suite | Cases per mode | Output SHA-256 prefix |
| --- | ---: | --- |
| renderframe | 1,000 | eae0d54418c6ae3a |
| renderlines3d | 1,000 | c276f8a5b22b00d4 |
| renderlines | 1,000 | f5172974506e4b68 |
| rhelperbuffers | 1,000 | 61317bb8af6d47c8 |
| rendermapterrain | 96 | 9d96556c55d569ce |
| rhelperdisplay | 1,000 | c7b9efed1fffe34b |
| itemhighlights | 1,000 | 9dea13bbf4123ab7 |
| shapes2d | 1,000 | 0c17673ec898ef01 |

The eight suites detected all 50 deliberate mutations. Ten neighboring renderer
suites also matched the original at 500 cases each.

The normal and quick builds produced identical `.text` sections. The
section's SHA-256 is
`452befefdb08c63915f7a8617dce98f4b737a98ec3765e1242e1a76ac1cc287e`.

The full build entered Practice on the `test2` map three times. Each run
continued the simulation for at least 40 seconds after selection. The logs
recorded rising completed-physics counts and no `EXCEPTION` line.

The wider regression sweep passed 132 of 136 suites, using client-wrapper
mode for `teamscreens` and the fixture's three-case run for `terraininit`.
The four failures were the existing `audiomixer1`, `cosblend`, `costest`, and
`rotencode` issues recorded in [KNOWLEDGE.md](../../KNOWLEDGE.md).

## Render-support completion

This batch added 73 engine ports, covering menus and widgets, HUD and scoreboards,
input, font and asset loading, world initialization, and the client loop.
The asset readers at `0x140029800` and `0x140196D60` now share `asset_stream.c`.

The following suites matched the installed executable in 1,000 cases per suite
through both the engine entry points and the client wrappers.

| Area | Comparison suites |
| --- | --- |
| Menus and widgets | `menudraw`, `menuscreens`, `menuoverlays`, `menupanels`, `menulaunch`, `menuservers` |
| HUD and diagnostics | `huddebug`, `hudinventory`, `hudprompts`, `hudround`, `hudstatus`, `rendersupport`, `scoreboards` |
| Input | `controllerpoll`, `pauseinput`, `vehicleinput` |
| Startup and assets | `assetstream`, `clientbootstrap`, `fontload` |

The normal and quick builds produced identical `.text` sections with SHA-256
`6b55c697de0377b1d92d08732b0e5b0ac09db766a132efe39df4f28011181bc0`.

Three full-client Practice runs covered startup, a fresh world load, game reset,
and repeated frame presentation. Each map ran for 40 seconds after its first
completed-tick sample, without an exception.

| Map | First completed-tick sample | Last completed-tick sample |
| --- | ---: | ---: |
| `test2` | 258 | 2,759 |
| `debugtest` | 90 | 2,591 |
| `rivercity` | 203 | 2,704 |

Closing the SDL window returned from the client loop and logged a WinMain
result of zero. Windows then reported `0xC00000FD` (stack overflow).
The build from before the render-support ports
(`.text` SHA-256 prefix `682599f544733af5`) reproduced the same exit status.

The regression sweep and the updated `teamscreens` fixture together passed 187
of 190 suites. `audiomixer1` and `costest` still hit access violations on both
sides, and `rotencode` has undeclared symbols in its fixture.

Window settings, the Practice arena debug path, and the terrain-mask fallback
retain the checkout's existing behavior. The Practice runs exercise the complete
client path. The smaller native comparisons exercise the individual routines
and selected branches listed above.

## Renderer coverage audit

The second pass searched the client modules for OpenGL slots, camera calls,
batch submission, texture upload, and other calls into the renderer. It added
17 ports and moved four existing renderer wrappers into the renderer scope.
Game-side geometry producers such as `0x14000C4C0` and `0x140013120` are
tracked separately. Their mesh submission and release routines are ported.
Both builders share engine code for vertex packing, adjacency index packing,
and material grouping. The quarter builder also uses engine code to publish
mesh parts. Both builders now use engine code for edge matching and for
writing triangle indices from quads or model templates. The main scans now
index voxels by coordinate. Shared engine code emits template vertices and
compacts unused vertices. The quarter builder also prepares triangle metadata
and commits recycled mesh slots through engine functions. The quarter object
and shape-instance scans, cube-face generation, and quad UV projection and
normal generation also run through engine code. Specialized template-shape
handling and the original mesh preparation helpers remain decompiled.

| Implementation | Additional renderer work |
| --- | --- |
| `world_images.c` | File and memory image decoding, crops and alpha overrides, generated textures, terminal atlas, terrain normals |
| `terrain_geometry.c` | Terrain subdivision geometry, LOD cache reuse and eviction, and GPU uploads |
| `gl_proc.c`, `render_targets.c` | Windows GL initialization and render-target recovery |
| `render_support.c` | Capsule outline submission |
| `world_block_maintenance.c` | Block mesh cleanup when recycling a loaded map |

The native comparisons cover pixel and vertex contents, GL call order, cache
hits and evictions, and both texture byte orders. Each passed with direct
engine calls and the client adapters.

| Suite | Cases per mode | Output SHA-256 prefix |
| --- | ---: | --- |
| `rendersupport` | 1,000 | `5b8253593e76d93d` |
| `worldimages` | 1,000 | `acb350f9d8c99c9a` |
| `worldimagebuild` | 16 | `f7bb76bb2dc99746` |
| `terrainsubdivision` | 160 | `75765a0480f11086` |
| `renderlifecycle` | 1,000 | `6b7d5697d8190483` |
| `blockmeshes` | 1,000 | `3cd2dce88027a572` |

The normal and quick builds produced identical `.text` sections with SHA-256
`899c9975ba66a658c15c1cdf0bd5385f825977a3fad4dbb8bd5644795abcb95f`.
The full build ran Practice on `test2` and `rivercity` for 40 seconds each,
with no logged exception. Completed physics ticks advanced from 133 to 2,634
on `test2` and from 140 to 2,640 on `rivercity`.

The regression sweep passed 191 of 194 suites. As in the previous sweep,
`audiomixer1` and `costest` hit access violations in both executables, and
`rotencode` could not compile because fixture globals lacked declarations.

The executable used for comparison was the installed `subrosa.exe`, SHA-256
`cc667f7d3c765a36940a8fcc583c7ee189fd1bdbf167e56e59ac3a9f6873ad12`.
