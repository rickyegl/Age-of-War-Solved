# Age of War, solved

How to beat Age of War on Impossible, worked out only from the game's own code.

![Victory screen](images/victory.png)

- A bot using real clicks and key presses won both full games it played on Impossible.
- The autopilot build won both full games it was tested on, also on Impossible.
- The plan wins 87% of 1,000 simulated games with human-like timing, and 94% with perfect timing.
- **It relies on a pause bug.** The same plan without it won 0 of 1,000 simulated games.

## Watch it play itself

1. Download [`autoplay-patcher.html`](autoplay/autoplay-patcher.html) (open it, then use the download button).
2. Open the downloaded page in a browser and choose your own copy of the Age of War SWF.
3. Open the patched file in a Flash player such as Ruffle, and pick a difficulty.

Press **A** to turn the autopilot on or off, and **Space** to pause. A game takes about 15 to 20 minutes. The autopilot pays normal prices and waits for normal training times. The game itself isn't included here because it isn't mine to share.

## Why it works

- **Impossible only doubles enemy unit health and damage.** The enemy ignores money and ages up every 8,000 frames (3:20).
- **Cheap bodies block as well as expensive ones.** Most enemy swings kill one unit, so a $15 Club man absorbs a hit that would cost you far more later.
- **Pausing resets every attack swing.** Heavy units need 12 or more frames to land a blow. Tap pause faster than that and they never do. Infantry fire on frame 7, so they still shoot.
- **Training continues while paused.** Queue five units, pause, and they are ready with no game time lost.
- **Some turrets fire at half their listed rate**, because their animation is longer than their reload.

## Play it yourself

**The tap:** press Space 4 to 5 times a second.

### 1. Stone Age wall (first 10 to 11 minutes)

- Buy the $200 Egg turret first. At $1,200, add a second spot and another Egg.
- Build only Club men and Slingshot men. Cap your army at 6, then 12, 16 and 20 as the enemy ages up.
- Use the meteor when 5 or more enemies bunch up.
- If enemies reach your base and you have 3 or fewer units, tap. Keep buying between taps.
- Don't evolve early.

### 2. Jump ages

- Wait for 45,000 XP and $25,000, then evolve three times in a row.
- If cash is short about a minute into the enemy's tank age, go as soon as you have the XP.

### 3. Attack

- Buy only Infantry ($2,000). Queue 5, pause until they finish training, unpause, repeat.
- Tap whenever the armies meet, and keep tapping at the enemy base.
- If the closest enemy is regular Infantry, don't tap unless you have fewer than 4 units.
- At 12 units or fewer with $6,000, stop tapping and queue more.

Try to win before the enemy's final age, about 13:20 of unpaused time. After that, attacks often stall.

![Final attack](images/attack.png)

## What's in here

| Folder | Contents |
| --- | --- |
| `autoplay/` | Autopilot source, the compiler that turns it into Flash bytecode, and the patcher page |
| `simulator/` | C port of the game rules, the tuned plan, and the 1,000-game validation |
| `training/` | Evolutionary training that found the Stone Age wall, and the attack search |
| `bot/` | External bot that plays through real mouse and keyboard input, with logs of its two wins |
| `tools/` | SWF script decompiler |

### Build the autoplay version from the command line

    python3 autoplay/build_autoplay.py age_of_war.swf

### Run the validation

    cd simulator
    gcc -O3 -march=native -w -o validate validate.c -lm -lpthread
    ./validate

### Run the external bot

    cd bot
    python3 ../tools/info.py age_of_war.swf
    python3 patch.py read 40 read.swf
    npm i @ruffle-rs/ruffle playwright-core
    CHR=/path/to/chrome node bot.mjs plan.json run1 read.swf 60

## Credits

Age of War belongs to its original creators. This is an unofficial fan project.
