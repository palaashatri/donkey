# Scripted UI tests

`donkey --ui-script FILE [--ui-report FILE]` runs a test script inside the
real desktop application. Input reaches the application as SDL events
pushed with `SDL_PushEvent`, so it takes the same path as a person's
keyboard: SDL event queue → Dear ImGui SDL3 backend → widgets. Assertions
then read the workspace, the session and Dear ImGui's state. The process
exits 0 and prints `donkey ui-test: PASS <script>` when every assertion
held, otherwise it prints each `donkey ui-test: FAIL line N (...)` and
exits 1.

Scripts live in `tests/ui/*.donkeyui` and run under CTest as
`ui.script_*` when the build has `-DDONKEY_UI_SMOKE_TEST=ON` (Linux CI runs
them under Xvfb; the package jobs run them on every platform, except the
scripts whose assertions are tied to one platform's fixture layout, marked in
the table below. On the former FreeBSD aarch64 CI job (dropped 2026-12-07),
whose VM was emulated, the timing
limits were reported but not enforced (`DONKEY_UI_NO_TIMING=1`), the CTest
wall-clock limit for these scripts was 600 s rather than 180 s, and the two
timing-only scripts, `virtualization` and `responsiveness`, were not run.

```bash
cmake --preset dev-linux -DDONKEY_UI_SMOKE_TEST=ON
cmake --build --preset dev-linux --parallel
xvfb-run -a ctest --preset dev-linux -R 'ui\.' --output-on-failure
# One script by hand, with its timing report:
xvfb-run -a build/dev-linux/apps/donkey/donkey --renderer software \
  --config-dir /tmp/donkey-ui --ui-script tests/ui/keyboard_ime.donkeyui \
  --ui-report /tmp/keyboard_ime.json build/dev-linux/tests/donkey_test_debuggee
```

## What the suite covers

| Script | Requirement | What it proves |
|---|---|---|
| `keyboard_ime` | A23, M1, M10 | Keyboard-only flow: `G` go-to by name, Enter, Alt+Left/Right history, `N` rename, `;` comment, Escape cancel, Ctrl+Z / Ctrl+Shift+Z (Cmd on macOS). IME composition (`SDL_EVENT_TEXT_EDITING`) is not inserted; committed UTF-8 (`SDL_EVENT_TEXT_INPUT`) is; the IME candidate position lies in the focused field's window; the edit survives a focus loss/gain mid-entry; unknown names are reported, not navigated to. |
| `id_conflicts` | A21 | The mouse sweeps the visible panels on the demo program (three functions' pseudocode, the disassembly, function and section lists); Dear ImGui must report no items with conflicting IDs. Regression: the decompiler listed the same note on several lines under one ID. |
| `gallery_keyboard` | M0 | The shared button, badge, search and table components on a test screen (Help → Component Gallery), reached with Tab (status badges are not tab stops) and driven by typing. |
| `virtualization` | M2 | A 1,000,000-row table, jumped across in 300 frames: at most 200 rows submitted per frame, Dear ImGui's persistent storage grows by at most 16 entries, p95 frame time ≤ 33 ms. |
| `display_dpi_device` | M10, A22 | Display-scale changes rebuild style and font scale (2.0, 1.25, 1.0); a window left where no display is gets moved back when a display is removed; a lost graphics device is recreated (twice) with both Dear ImGui backends, and drawing continues. Runs on the software renderer and on the default renderer (SDL_GPU where available). |
| `layout_save` + `layout_restore` | A22 | A panel undocked in one run is still floating in the next: the dock layout persists in the per-user preference directory (or `--config-dir`). |
| `theme_save` + `theme_restore` | G17 | The Theme window opens and focuses; a font-scale change made through the window's apply-and-save path (`theme_set_font_scale`, `assert_theme_font_scale` reads the token and the live style's `FontScaleDpi`) is still the loaded font scale in the next run with the same `--config-dir`, and `theme_reset` restores the built-in tokens (`assert_theme_accent` reads the accent token and the live check-mark colour). Colour-picker and slider drags have no mouse command in the harness, so they are not driven; the fields they call are the shared components the Gallery window exercises by keyboard. |
| `xref_graph` | G17-T4, G10-T4 | The Xref Graph window draws the call neighbourhood of `main` in the debuggee: 5 functions and 4 calls one call deep, 11 and 11 two deep, both the CLI's call graph walked the same way (`donkey-cli callgraph --json`). The Xrefs window names the function containing each end of a reference (`assert_function_containing`), and the graph header shows the selected function's readable name. Checked by mutation: ignoring the depth and making the containing-function lookup return nothing each fail the script. Runs on Linux x86-64 only, because it asserts that debuggee's call graph. |
| `symbols` | G17-T3 | The Symbols window lists the hierarchy fixture's 90 symbols (the loader's count, as `donkey-cli info` reports), shows `_ZN5ShapeD2Ev` as `Shape::~Shape()`, and filters case-insensitively: `Shape` keeps 7 symbols and `shape ~` keeps 3, both as `nm -C` finds them. Runs on Linux x86-64 only, because it asserts that fixture's loader counts. |
| `search` | G17-T2 | The Search window: bytes (with ?? wildcards) find the one `/lib64` at 0x318, an immediate number (8) finds `sub rsp, 8` at 0x1004, a regular expression finds the pushes, and refused patterns report `search.pattern`, `search.regex` and `search.value`. Hits are shown with their bytes or instruction text. Runs on Linux x86-64 only, because it asserts that debuggee's fixed offsets. |
| `command_palette` | G17-T1 | Ctrl/Cmd+Shift+P opens the palette; words filter the commands, Down and Enter run the chosen one, Escape closes it; a "Show" command shows and focuses its window; a disabled command (Undo with nothing to undo) is listed but does not run. Checked by mutation: Undo always enabled fails it. |
| `rename` | G12-T3 | F2 in the Decompiler renames the selected local through the session: a parameter, then a frame slot; the typed name appears in the pseudocode, undo/redo take it back and reapply it, and a C keyword is refused in the modal. |
| `types` | G05-T4 | The Types panel lists a project's type store (`ui_point` and the `int` its fields use), shows the selected type's declaration and ABI size/alignment, and "Set Type…" from the palette applies it to main's first parameter by id: the Locals list and the pseudocode show `struct ui_point a0`, and undo/redo take it back and reapply it. The project is built from the debuggee by the CLI, so it runs on every platform. |
| `sync` | G17-T5 | The disassembly, hex dump, decompiler and graph share one selection: a selection made in one view reaches the others, and turning Follow Selection off freezes them where they were until it is turned back on. Addresses are looked up by name, so it runs on every platform. |
| `emulate` | G27-T3 | The Decompiler's Emulate panel gesture (`emulate_run`, as its Run button and the menu/palette entries drive it) interprets the selected function's verified IR on a scheduler thread: the debuggee's `donkey_debuggee_tick` with `rdi=7` and a writable image returns (the preset register is asserted in the outcome) and the result is stored as a comment at the function and asserted; read-only, the same run stops with `ir.eval_memory` and that comment is stored too. Runs on x86-64 hosts only, because the preset register name is x86-64's. |
| `emulate_stop` | G27-T4b | The "Emulate from stop" gesture (`emulate_from_stop`, as the Debugger panel's stopped-only button and the menu/palette entries drive it) captures a debugger stop through T4a on a scheduler thread: with no target stopped it is refused `emulation.target_not_stopped` (asserted on every host); behind `require_native_debugger`, a real breakpoint stop at `donkey_debuggee_tick` is emulated from -- the captured static PC is that function (`assert_emulate_from_stop_pc`, `assert_emulate_from_stop_ran`: a completed outcome, or T4a's `emulation.address_space` refusal at the ASLR stop, which is the core outcome on Windows x64) and the target is still stopped there afterwards (`assert_debug_stopped`), never resumed or written. The from-stop comment store is not script-proven (no outcome exists at that ASLR stop; the store paths are `emulate`'s). |
| `script_console` | G31-T2 | The in-app Script Console runner against the live session (on `tiny-elf-x86_64`, passed as FILE): `script_line` submits JSON-RPC requests (`hello`, `rename`, `decompile`, `ui.navigate`, `debug.launch`, `ir`) to the runner's worker, `wait_script` yields frames until it is idle, the rename lands in the session snapshot and shows in the decompiled text, the queued navigation moves the selection on the render-thread drain, the launch queues only the consent request, and the `ir` read returns the verified IR as `donkey.ir.v2` JSON under the renamed function (G31-T3). Backend equivalence and Stop-drops-result are covered headless by `RpcBackend.*`/`ScriptRunner.*`. |
| `classes` | G10-T4 | The Classes window lists the hierarchy fixture's RTTI (passed as FILE): each class's direct bases in declaration order (`assert_rtti_class`, `assert_rtti_bases`; a mutated expectation fails the script). Runs on ELF hosts (Linux and FreeBSD); the PE and Mach-O readers do not load Itanium RTTI. |
| `readable_names` | G10-T4 | Function names are shown readable (`_ZN5ShapeD2Ev` as `Shape::~Shape()`, `main` as `main`) through `assert_function_name`, which reads the text the Functions list and the other views draw with. Runs on Linux x86-64 only, because it asserts that fixture's addresses. |
| `responsiveness` | DESIGN §12.2 | With 8 background analysis threads, input-to-frame p95 ≤ 50 ms. |
| `idle_cpu.py` (`ui.idle_cpu`) | #401 | Opens `tiny-elf-x86_64` with `--renderer software --no-vsync` (so presentation VSync cannot mask an unpaced redraw loop), waits for analysis to settle, and checks that idle CPU over 10 s stays well below the 40% ceiling on Linux (`/proc`), macOS (`ps`) and Windows (`GetProcessTimes`), while `frame_wait_ms` keeps active background work (`Workspace::has_background_activity`) polling at 50 ms with draw-fingerprint skipping so updates appear without mouse input. |
| `screenshots` | docs | Captures `docs/images/screenshots/` from the demo program (`tests/fixtures/demo/demo.c`): workspace, jump-table switch, DWARF prototype, component gallery and, where a native debugger exists, a breakpoint stop. Files go to `$DONKEY_SCREENSHOT_DIR` as BMP; `tools/screenshots_to_png.py` converts them. The `package` workflow's manual run commits every platform's set. |

## Timing report

`--ui-report` writes `donkey.ui_report.v1` JSON with `count`, `p50`,
`p95`, `p99` and `max` (milliseconds, nearest-rank percentiles) for:

- `frame`: from `ImGui::NewFrame` to draw submission. It excludes
  present/vsync, which scripted runs disable.
- `input`: from `SDL_PushEvent` to submission of the frame that consumed the
  event. `input_under_load` is the subset recorded while `background_load`
  threads ran.
- `frame_interval`: wall time between frames, including present and the
  display server. This depends on the environment. Under Xvfb with the
  software renderer it was about 136 ms per frame on the 4-core sandbox where
  this harness was written, because the display server copies every frame.
  It says nothing about Donkey's own cost, and no threshold applies to it.
- Labels named by `measure` / `sweep`.

The reports are measurements of the machine they ran on. They are not
benchmarks of a reference machine (DESIGN §12.2 asks for one). The CI
artifacts keep them per platform.

## Limits

- A test cannot change a monitor's real DPI or unplug one. `scale` reports a
  new scale through the same event SDL sends. `display_removed` pushes the
  event after the window was moved where no display is. On window managers
  that refuse off-screen positions (macOS), that part is skipped and logged
  with `NOTE display-removal recovery not exercised`.
- Device loss is injected as `SDL_EVENT_RENDER_DEVICE_LOST`. A failed
  SDL_GPU command buffer takes the same recreation path at runtime. A real
  driver reset was not reproduced.
- SDL starts text input (and so the OS IME) only for the window that has
  keyboard focus. When the test window has none (some headless displays), the
  SDL side of `assert_text_input` is logged as not checked rather than
  passed.
- During a scripted run the application ignores window focus events that
  the script did not push (they carry a marker in `data1`). On macOS each
  UI test that CTest starts in parallel takes the OS focus, and Dear ImGui
  clears its key state on focus loss, which dropped a scripted key press in
  CI. `os_focus_lost` checks that such an event no longer does.
- Screen readers are not covered: Dear ImGui exposes no accessibility tree.

## Commands

Input and environment (each waits 6 frames afterwards):
`key SPEC` (e.g. `g`, `enter`, `shortcut+shift+z` where `shortcut` is Cmd on
macOS and Ctrl elsewhere, `ctrl+z`, `alt+left`, `semicolon`,
`tab`, `pagedown`), `text UTF-8…`, `ime_compose UTF-8…`, `focus_lost`,
`focus_gained`, `scale F`, `move_window X Y`, `display_removed`,
`device_lost`, `undock WINDOW`, `gallery_open`, `gallery_close`,
`theme_open`, `theme_close`, `theme_set_font_scale F`, `theme_reset`,
`focus_window WINDOW`, `os_focus_lost` (an unmarked focus loss in the same
frame as the next input), `select_function NAME`, `select_local ROW|KEY-PREFIX`
(selects the local F2 renames), `select_type NAME|-` (selects a row of the Types
panel, `-` clears it), `select_in_view VIEW ADDRESS|NAME`,
`follow_selection 0|1`, `screenshot NAME`,
`debug_run_to NAME`, `debug_terminate`, `assert_debug_stopped` (fails unless
the target is stopped). Emulation (G27-T3): `emulate_run
[--writable] [--heap BYTES] [--max-steps N] [name=value ...]` (runs the selected
function with the Emulate panel's inputs), `wait_emulate` (blocks until the run
finishes; scripts only, like `wait_search`), `emulate_store_comment`,
`emulate_store_data` (stores the last run's result as an ordinary annotation).
Emulation from a stop (G27-T4b): `emulate_from_stop` (runs the stopped-only
gesture; refused `emulation.target_not_stopped` while no target is stopped),
`assert_emulate_from_stop_ran` (a core outcome was reached: an emulation
outcome, or the `emulation.address_space` refusal at an ASLR stop),
`assert_emulate_from_stop_pc ADDRESS|NAME` (the captured stop's static PC).

Script runner (G31-T2): `script_line JSON` (one JSON-RPC request line, the
rest of the line verbatim), `script_file PATH` (one request per line),
`script_stop`, and `wait_script [ms]` (yield frames until the runner is
idle; queued `ui.*` actions are applied by those frames).

Flow: `frames N`, `wait_idle [ms]`, `wait_pseudocode [ms]` (until the decompiler has finished the
function containing the selection), `measure LABEL FRAMES`,
`sweep LABEL FRAMES` (jumps the gallery table every frame),
`hover_sweep XSTEP YSTEP WINDOW` (moves the mouse over the panel WINDOW on a grid, one stop a frame, and
fails if Dear ImGui reports items with conflicting IDs under it),
`background_load [THREADS]`, `stop_background_load`, `storage_baseline`,
`require_window_off_display` … `end_require`, `require_native_debugger` …
`end_require`, `dump_nav`, `quit`.

Assertions: `assert_selected ADDRESS|NAME`, `assert_view_followed VIEW ADDRESS|NAME` (VIEW is
`disassembly`, `hex`, `decompiler` or `graph`: the address that view last brought into view),
`assert_pseudocode TEXT` (the decompiler's current text
contains TEXT), `assert_pseudocode_absent TEXT` (it does not),
`assert_annotation rename|comment|code|data ADDRESS|NAME TEXT|-` (`-` means the
annotation is absent; `data` takes the DataRange text, `ELEMENT:COUNT`),
`assert_annotation_contains rename|comment|code|data ADDRESS|NAME TEXT` (the
stored annotation contains TEXT),
`assert_emulate_returned [VALUE]` (decimal or 0x; omitted checks only that the
run returned), `assert_emulate_stopped CODE`, `assert_emulate_register NAME VALUE`,
`assert_emulate_error CODE` (the run was refused with that diagnostic code),
`assert_local_rows_min N` (the Decompiler's Locals list),
`assert_local_key ROW KEY`, `assert_local_kind ROW arg|frame`,
`assert_local_shown ROW NAME|-` (the name the list shows),
`assert_local_name FUNCTION ROW NAME|-` (the user name the session stores for that row),
`assert_local_name_selected FUNCTION NAME|-` (for the selected row),
`assert_local_type FUNCTION ROW TEXT...|-` (the stored type template for that row),
`assert_local_type_selected FUNCTION TEXT...|-` (for the selected row),
`assert_local_type_shown ROW TEXT...|-` (the declaration the Locals list shows for that row),
`assert_type_rows N` (the Types panel's rows under its filter), `assert_type_rows_min N` (at least
N rows: a save also attaches the debuggee's DWARF types, G05-T1), `assert_type_selected NAME|-`,
`assert_type_detail TEXT...` (the summary the Types panel shows for the selected type),
`assert_focus WINDOW`, `assert_text_input 0|1`, `assert_ime_rect`,
`assert_scale F`, `assert_window_on_display`, `assert_graphics_resets N`,
`assert_floating WINDOW`, `assert_docked WINDOW`,
`assert_gallery_rows_max N`, `assert_gallery_selected ROW`,
`assert_theme_open 0|1`, `assert_theme_font_scale F`,
`assert_theme_accent R G B A`,
`assert_gallery_scrolled_past ROW`, `assert_storage_growth_max N`,
`assert_p95 LABEL MS`, `assert_p99 LABEL MS` (with `DONKEY_UI_NO_TIMING` set:
printed as a NOTE, not enforced), `assert_no_error`,
`assert_script_output TEXT` (some Script Console output line contains TEXT),
`assert_script_idle`.