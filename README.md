<h1 align="center">hez-gta-re3: Liberty City Stories</h1>
<p align="center">An unfinished alpha of reLCS, the reversed source code of <a href="https://www.rockstargames.com/games/libertycitystories">Liberty City Stories</a>.</p>

<p align="center">
  <a href="https://github.com/aap/librw">
    <img src="https://img.shields.io/badge/Renderer-librw-4a86cf" alt="librw">
  </a>
  <a href="#install">
    <img src="https://img.shields.io/badge/Platform-Windows%20%26%20Linux-ffbc00" alt="Windows and Linux">
  </a>
  <a href="https://matrix.to/#/!BCV-IYb819C5PB3OpCbOS9rYdShCh66suEpX4nWyUoQ?via=matrix.org">
    <img src="https://img.shields.io/badge/Chat-Matrix-c8102e?logo=matrix&logoColor=white" alt="Chat on Matrix">
  </a>
  <a href="https://www.buymeacoffee.com/hezkore">
    <img src="https://img.shields.io/badge/Buy%20Me%20a%20Coffee-Donate-ffdd00?logo=buymeacoffee&logoColor=white" alt="Donate">
  </a>
</p>

> [!WARNING]
> This branch is an unfinished alpha. Expect nothing but a broken game.\
> Issues about it will most likely not be fixed.

## About

The re3 team left reLCS unfinished when their repository was taken down.\
The game starts and plays, but pieces are missing.

The finished games are [GTA III](https://github.com/hezkore/hez-gta-re3/tree/master/) and [Vice City](https://github.com/hezkore/hez-gta-re3/tree/miami/).\
The last README from the re3 team is kept as [ORIGINAL_README.md](ORIGINAL_README.md).

## Install

You **must** own the game. Liberty City Stories was never sold for PC, so that means [the mobile release](https://play.google.com/store/apps/details?id=com.rockstargames.gtalcs), or a PSP or PS2 copy.

1. Extract [lcs_dist.7z](http://gta.rockstarvision.com/lcs_dist.7z), the game data the re3 team converted, to a folder of your choice.\
   For sharper HUD textures, extract [lcs_dist_hires.7z](http://gta.rockstarvision.com/lcs_dist_hires.7z) over its `models` folder.
2. Copy the music, cutscene and news files from your copy into its `audio` folder.\
   That is the `AUDIO` folders of a PS2 disc, or the `MUSIC`, `CUTSCENE` and `NEWS` folders of a mobile install.
3. Download the reLCS zip for your system from the newest [nightly](https://github.com/hezkore/hez-gta-re3/releases), extract it over the folder, and run `reLCS`.

Start options, the debug menu and more are explained in the [wiki](https://github.com/hezkore/hez-gta-re3/wiki).

## Building

Clone with `git clone --recursive -b lcs https://github.com/hezkore/hez-gta-re3.git`

<details><summary>Linux</summary>

You need the development files for glfw, OpenAL, libsndfile, mpg123 and OpenGL. On Debian and Ubuntu that is:
```
sudo apt install libglfw3-dev libopenal-dev libsndfile1-dev libmpg123-dev libgl1-mesa-dev
```
Then generate the makefiles and build:
```
./premake5Linux --with-librw gmake2
make -C build config=release_linux-amd64-librw_gl3_glfw-oal
```
Reading the keyboard from the X server needs glfw 3.4 or newer. With an older glfw, add `--no-x11-keyboard` to premake.

</details>

<details><summary>Windows</summary>

You need Visual Studio with the v142 toolset and the [DirectX 9 SDK](https://archive.org/details/dxsdk_jun10).\
Run `premake-vs2019.cmd`, then open the solution in `build` and build it.\
An OpenAL build needs `OpenAL32.dll` and `libmpg123-0.dll` next to the exe, from `vendor/openal-soft/dist/Win64` and `vendor/mpg123/dist/Win64`.

</details>

Copy the files in `gamefiles` to the game folder, and put the `reLCS` binary next to them.

## License

We don't feel like we're in a position to give this code a license.\
The code should only be used for educational, documentation and modding purposes.\
We do not encourage piracy or commercial use.\
Please keep derivate work open source and give proper credit.
