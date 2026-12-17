# M0SS-416

Based on **MiniDexed**, forked from
[soyersoyer/MiniDexed](https://github.com/soyersoyer/MiniDexed) at commit
[`30c6f530810c8dec682db85118b232d446e9ae8f`](https://github.com/soyersoyer/MiniDexed/commit/30c6f530810c8dec682db85118b232d446e9ae8f).

## Building

Use an `aarch64-none-elf` toolchain with GNU Make and GNU getopt. The target is
`RPI=3`.

For a fresh checkout, initialize the dependencies and apply the root-level
[dependencies.patch](dependencies.patch):

```sh
git clone --recurse-submodules https://github.com/marchingband/M0SS-416.git
cd M0SS-416
./submod.sh
git apply dependencies.patch
```

The patch contains the local Circle changes and Synth_Dexed microtuning support.
It applies to Circle `f18c60fa38042ea7132533e658abfafd5bd63435` and Synth_Dexed
`22b444b5ccb2c485f0edf966117a4e4c31d941a8`, selected by `submod.sh`.

Build the dependencies, including `circle-stdlib/libs/circle/addon/WS28XX`, then
build the firmware in `src/`. The output is `src/kernel8.img`.

## Experimental multi-TG firmware

See [multi-TG controls, design and test plan](docs/multi-tg.md).

## Acknowledgements

This is a fork of MiniDexed. Special thanks to:

- [raphlinus](https://github.com/raphlinus) for the [MSFA](https://github.com/google/music-synthesizer-for-android) sound engine
- [asb2m10](https://github.com/asb2m10/dexed) for the [Dexed](https://github.com/asb2m10/dexed) software
- [dcoredump](https://github.com/dcoredump) for [Synth Dexed](https://codeberg.org/dcoredump/Synth_Dexed), a port of Dexed for embedded systems
- [rsta2](https://github.com/rsta2) for [Circle](https://github.com/rsta2/circle), the library to run code on bare metal Raspberry Pi (without a Linux kernel or operating system) and for the bulk of the MiniDexed code
- [smuehlst](https://github.com/smuehlst) for [circle-stdlib](https://github.com/smuehlst/circle-stdlib), a version with Standard C and C++ library support
- [Banana71](https://github.com/Banana71) for the sound design of the [Soundplantage](https://github.com/Banana71/Soundplantage) performances shipped with MiniDexed
- [BobanSpasic](https://github.com/BobanSpasic) for the [MiniDexedLibrarian](https://github.com/BobanSpasic/MiniDexedLibrarian) software, [MiniDexed performance converter](https://github.com/BobanSpasic/MDX_PerfConv) and [collection of performances for MiniDexed](https://github.com/BobanSpasic/MDX_Vault)
- [diyelectromusic](https://github.com/diyelectromusic/) for many [contributions](https://github.com/probonopd/MiniDexed/commits?author=diyelectromusic)
- [dwhinham/mt32-pi](https://github.com/dwhinham/mt32-pi) for creating networking support for Circle
- [omersiar](https://github.com/omersiar) for porting networking support to MiniDexed
- [soyersoyer](https://github.com/soyersoyer) for sound and other improvements, and for debugging
