# cookie-clicker-u
A native C++/SDL2 port of **Cookie Clicker v1.0403** (Christmas 2013 build) for the **Nintendo Wii U**.

Built from the ground up with `devkitPro` (`wut` + `SDL2`) to run at a locked 60 FPS with full GamePad touchscreen support, analog stick cursor navigation, and Wii Remote IR pointer controls.

if you wanna do a pull req or smth please do

---

## Features
* **Faithful v1.0403 Engine:** All 10 classic buildings (Cursor through Antimatter Condenser), ~130+ upgrades, and ~100+ achievements with exact pricing, CpS formulas, and unlock conditions.
* **Grandmapocalypse & Seasonal Events:** Includes the Grandma research tech tree, all 10 orbiting Wrinklers, Golden & Wrath Cookies (Frenzy, Lucky, Clot, Elder Frenzy, Click Frenzy x777, Cookie Chains), Santa's 15-stage evolution, and flying Christmas Reindeer.
* **Heavenly Chips & Soft Reset:** Full prestige system with geometric Heavenly Chip progression and persistent stats.
* **Native Wii U Controls:** Supports GamePad touchscreen tapping, analog stick cursor movement, face-button rapid baking, and Wii Remote IR pointing.
* **Compatible Save System:** Auto-saves every 60 seconds (and on exit) to `sd:/wiiu/apps/CookieClickerWiiU/save.txt` using the original v1.0403 Base64 bit-compressed format.

---

## Installation
1. Download `CookieClickerWiiU.wuhb` from the Releases page.
2. Copy `CookieClickerWiiU.wuhb` to `sd:/wiiu/apps/CookieClickerWiiU/CookieClickerWiiU.wuhb` on your Wii U SD card.
3. Launch **Cookie Clicker** directly from the Wii U Menu (requires **Aroma**).

---

## Controls

| Input | Action |
| :--- | :--- |
| **GamePad Touchscreen** | Tap the Big Cookie, Golden Cookies, Reindeer, Wrinklers, Santa, Upgrades, Store items, and Menu tabs |
| **Left Analog Stick** | Move the virtual hand cursor |
| **Wii Remote IR Pointer** | Point directly at the screen to move the cursor |
| **A Button** | Click whatever is under the cursor |
| **B / X / Y Buttons** | Rapid-fire click the Big Cookie from anywhere |
| **Right Analog Stick** | Scroll the Building rows or Store list |
| **+ (Start)** | Save game to SD card and exit |

---

## Building from Source
Requires [devkitPro](https://devkitpro.org) with `wut` and Wii U SDL2 portlibs (`wiiu-sdl2`, `wiiu-sdl2_ttf`, `wiiu-sdl2_image`, `wiiu-sdl2_mixer`):

```bash
make
wuhbtool build/CookieClickerWiiU.rpx CookieClickerWiiU.wuhb \
  --content=romfs \
  --icon=meta/icon.png \
  --tv-image=meta/tv.png \
  --drc-image=meta/drc.png \
  --name="Cookie Clicker" \
  --short-name="Cookie Clicker" \
  --author="Zhen"
```

---

## Credits & Licensing
* **Original Game & Art:** [Cookie Clicker](https://dashnet.org) by **Orteil** & **Opti** (DashNet). Original Cookie Clicker sprites and game design remain the property of Orteil / DashNet.
* **Music:** See below.
* **Font:** *Kavoon* by Viktoriya Grabowska (SIL Open Font License).
* **Port Code:** Licensed under the MIT License.

---

## Music Credit
–––––––––––––––––––––––––––––
Music By: Melota Records 
Link: https://goo.gl/peHHCX
–––––––––––––––––––––––––––––

---

## Did I use AI to make this?
Unfortunately, yes. I wish I knew how to code this but there is literally like no other Cookie Clicker Wii U port around to play. One day I might come back to redo this without AI, unless that day is after its already taken over. Sorry, AI haters. I can say with full certainty that no asset has been modified by AI tools, though. Took it directly from the source. I may vibecode but I very much hate AI image and video generation. This is getting sidetracked, so I'll stop typing here.
