# space_linker

`space_linker` repairs PNG maze maps by permanently opening a shortest four-direction channel from each black dead zone to the outside. Each source image stays unchanged; the result is written beside it as `pass_<filename>.png`.

## Pixel rules

- The PNG is decoded to RGBA. A pixel is initially black when its alpha is at least `--alpha-threshold` and its brightest RGB channel is at most `--black-threshold`.
- Defaults (`--alpha-threshold 1 --black-threshold 0`) mean visible, exact RGB black is open. Other pixels, including white, are walls.
- Connectivity uses only up, left, right, and down.
- Starting from every black pixel on the outer ring, the tool floods four-connected black pixels. It repeatedly connects the nearest remaining dead zone to the current reachable set, updating that set after every tunnel. If the outer ring has no black pixel, it first opens one shortest entrance from the border and continues from there.
- The union of shortest paths is written permanently: new channel pixels become opaque black. All other RGBA pixels retain their original values. The saved PNG is decoded again and checked to ensure every black pixel is reachable from the outer ring.
- If shortest paths tie, the result is deterministic. Existing `pass_` images are never scanned as inputs.

The current `res` set has 101 opaque, palette-indexed PNGs containing only pure black and pure white, so the defaults match those maps exactly.

## Build on Windows

From this directory, configure with the Visual Studio 2026 generator and build Release:

```powershell
cmake -S . -B build -G "Visual Studio 18 2026"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Usage

Without an input path, the program scans the current working directory. It scans only that directory by default; use `--recursive` to include subdirectories.

```powershell
.\build\Release\space_linker.exe ..\..\..\res
```

Available options:

```text
--recursive
--overwrite
--black-threshold 0..255
--alpha-threshold 0..255
--help
```

Existing outputs are skipped unless `--overwrite` is supplied. For example, process every PNG below `res` and replace old `pass_` files:

```powershell
.\build\Release\space_linker.exe ..\..\..\res --recursive --overwrite
```
