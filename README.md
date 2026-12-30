<p align="center">
  <img src="res/images/logo_1024.png" alt="Logo" width="200">
</p>

<h1 align="center">hez-gta-re3</h1>
<p align="center">A fork of re3 and reVC, the reversed source code of <a href="https://store.rockstargames.com/game/buy-grand-theft-auto-the-trilogy">GTA III</a> and <a href="https://store.rockstargames.com/game/buy-grand-theft-auto-the-trilogy">Vice City</a>.<br>
Smooth at any framerate, and still plays just like the original.</p>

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

<p align="center">
  <a href="#install"><b>Download Here!</b></a>
</p>

## About

GitHub took down the original re3 repository, so this fork started from the last version of it I had.\
The last README from the re3 team is kept as [ORIGINAL_README.md](ORIGINAL_README.md).

[GTA III](https://store.rockstargames.com/game/buy-grand-theft-auto-the-trilogy) lives on the [master](https://github.com/hezkore/hez-gta-re3/tree/master/) branch, [Vice City](https://store.rockstargames.com/game/buy-grand-theft-auto-the-trilogy) on the [miami](https://github.com/hezkore/hez-gta-re3/tree/miami/) branch.\
And an unfinished alpha of [Liberty City Stories](https://www.rockstargames.com/games/libertycitystories) on the [lcs](https://github.com/hezkore/hez-gta-re3/tree/lcs/) branch.

Runs on Windows and Linux.

## Vision

A stable, reliable and bug-free way to play [GTA III](https://store.rockstargames.com/game/buy-grand-theft-auto-the-trilogy) and [Vice City](https://store.rockstargames.com/game/buy-grand-theft-auto-the-trilogy).

* Crashes and bugs are fixed
* Attempt to bring back what the PC version lost from the PS2 version
* Some quality of life enhancements, as long as they keep the original gameplay
* Changes to the original gameplay are optional, and discussed before implemented

## Changes and Enhancements

* The game runs internally at 30 FPS like on the PS2, and is interpolated to any framerate
* Widescreen and ultrawide support, with the HUD and cutscenes kept in shape
* Full gamepad support, with the PS2 controller setups and a GTA IV setup
* Much of what SilentPatch, SkyGFX, GInput and the widescreen fix add are built in

And much more.

<p align="center">
  <a href="res/images/demo1.png"><img src="res/images/demo1.png" alt="Screenshot" width="32%"></a>
  <a href="res/images/demo2.png"><img src="res/images/demo2.png" alt="Screenshot" width="32%"></a>
  <a href="res/images/demo3.png"><img src="res/images/demo3.png" alt="Screenshot" width="32%"></a>
</p>

## Install

You **must** own the original PC games, [GTA III](https://store.rockstargames.com/game/buy-grand-theft-auto-the-trilogy) for re3 and [Vice City](https://store.rockstargames.com/game/buy-grand-theft-auto-the-trilogy) for reVC.\
Both come in [Grand Theft Auto: The Trilogy](https://store.rockstargames.com/game/buy-grand-theft-auto-the-trilogy).

> [!IMPORTANT]
> The Definitive Edition remaster does **not** work!\
> Only the original PC games do.

Download the zip for your game and system from the newest [nightly](https://github.com/hezkore/hez-gta-re3/releases).\
Extract it over the game folder, and run `re3` or `reVC` from there.

Start options, the debug menu and more are explained in the [wiki](https://github.com/hezkore/hez-gta-re3/wiki).

## Modding

Asset mods, such as models, textures, handling and scripts, work the same as in the original games.\
CLEO scripts work with [CLEO Redux](https://github.com/cleolibrary/CLEO-Redux).\
Mods that change the code, such as dll and asi mods, do not work.

## Building

Clone with `git clone --recursive https://github.com/hezkore/hez-gta-re3.git`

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

You need Visual Studio with the v142 toolset and the [DirectX 9 SDK](https://archive.org/details/dxsdk_jun10).
Run `premake-vs2019.cmd`, then open the solution in `build` and build it.\
An OpenAL build needs `OpenAL32.dll` and `libmpg123-0.dll` next to the exe, from `vendor/openal-soft/dist/Win64` and `vendor/mpg123/dist/Win64`.

</details>

Copy the files in `gamefiles` into the game folder, next to the binary.

## Contributing

[Issues](https://github.com/hezkore/hez-gta-re3/issues), [discussions](https://github.com/hezkore/hez-gta-re3/discussions) and [pull requests](https://github.com/hezkore/hez-gta-re3/pulls) are welcome.\
Code follows the [coding style](CODING_STYLE.md).\
A fix for a bug in the original game goes behind `FIX_BUGS`, with the original code kept in the `#else`.\
Changes to the original gameplay must be discussed first.

## Original re3 History

> re3 was started sometime in the spring of 2018,
> initially as a way to test reversed collision and physics code
> inside the game.
> This was done by replacing single functions of the game
> with their reversed counterparts using a dll.
>
> After a bit of work the project lay dormant for about a year
> and was picked up again and pushed to github in May 2019.
> At the time I (aap) had reversed around 10k lines of code and estimated
> the final game to have around 200-250k.
> Others quickly joined the effort (Fire_Head, shfil, erorcun and Nick007J
> in time order, and Serge a bit later) and we made very quick progress
> throughout the summer of 2019
> after which the pace slowed down a bit.
>
> Due to everyone staying home during the start of the Corona pandemic
> everybody had a lot of time to work on re3 again and
> we finally got a standalone exe in April 2020 (around 180k lines by then).
>
> After the initial excitement and fixing and polishing the code further,
> reVC was started in early May 2020 by starting from re3 code,
> not by starting from scratch replacing functions with a dll.
> After a few months of mostly steady progress we considered reVC
> finished in December.
>
> Since then we have started reLCS, which is currently work in progress.

## License

We don't feel like we're in a position to give this code a license.\
The code should only be used for educational, documentation and modding purposes.\
We do not encourage piracy or commercial use.\
Please keep derivate work open source and give proper credit.
