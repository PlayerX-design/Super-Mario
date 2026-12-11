# Super Mario Engine (EL2003 COAL Semester Project)

A 16-bit platform game in x86 Assembly, built with NASM as `MARIO.COM` and run in DOSBox.

## Team

| Name | Roll number | Modules |
|------|-------------|---------|
| Student 1 | 25F-XXXX | 1 to 6 (engine and graphics), level design, repo, README, final build |
| Student 2 | 25F-XXXX | 7 to 10, 15 (keyboard, timer, player, collision, game flow) |
| Student 3 | 25F-XXXX | 11 to 14 (enemies, blocks, HUD, states) |

## Files

`constants.inc` is the team contract (calling convention, coordinates, naming, layout, file ownership). Everyone follows it.

| File | Owner | Contents |
|------|-------|----------|
| `constants.inc` | shared | All constants (`EQU`) and the team rules |
| `data.inc` | shared | Every shared variable |
| `mario.asm` | Person 1 | Include order, memory check, `Start`, DOS exit |
| `video.inc` | Person 1 | `SetVideoMode13`, `RestoreTextMode`, `PutPixel`, `FillRect`, `ColourTest`, `ClearBuffer`, `ShowBuffer` |
| `tiles.inc` | Person 1 | `DrawTile`, `DrawMap`, `GetTile`, `SetTile`, `ResetMap` |
| `level.inc` | Person 1 | `map_original` (60 x 12), `ent_start` |
| `sprites.inc` | Person 1 | `DrawSprite`, `SpriteTest`, `DrawHero` |
| `spritedata.inc` | Person 1 | All sprite artwork |
| `camera.inc` | Person 1 | `ResetCamera`, `UpdateCamera`, `FollowHero` |
| `keyboard.inc` | Person 2 | `InstallKeyboard`, `KeyboardISR`, `RemoveKeyboard` |
| `timer.inc` | Person 2 | `InstallTimer`, `TimerISR`, `WaitTick`, `CountClock`, `RemoveTimer` |
| `player.inc` | Person 2 | `UpdateHero`, `SetHealth`, `HeroHeight` |
| `collision.inc` | Person 2 | `IsSolidAt`, `SideSolid`, `MoveHeroX`, `MoveHeroY`, `Overlap`, `StompTest`, `CheckEnemyCollision`, `CheckFlag` |
| `gameflow.inc` | Person 2 | `BeginDeath`, `FinishDeath`, `BeginWin`, `FinishWin`, `StateDying` / `StateWinSeq`, `ResetLevel`, `NewGame`, `UpdateGameFlow`, `DebugKeys`, `Cleanup` |
| `enemies.inc` | Person 3 | `UpdateEnemies`, `ActivateEnemies`, `UpdateOneEnemy`, `EntMoveX`, `EntFall`, `EntSolid`, `EntTouchesHero`, `EntTouchesEnt`, `ShellKills`, `ResolveHeroEnemies`, `HeroMeetsEnemy`, `StompEnemy`, `KickShell`, `HurtHero`, `AwardStomp`, `EntSprite`, `DrawEnemies` |
| `blocks.inc` | Person 3 | `TriggerBlock`, `StartBump`, `StartCoinPop`, `SpawnDebris`, `SpawnMushroom`, `UpdateMushroom`, `CollectCoins`, `AddCoin`, `AddLife`, `UpdateBlockFX`, `DrawBlockFX`, `ResetItems` |
| `hud.inc` | Person 3 | `AddScore`, `AddFlagPoints`, `NumToDigits`, `DrawGlyph`, `DrawText`, `DrawNumber`, `DrawCentered`, `DrawHUD` |
| `states.inc` | Person 3 | `RunState` (jump table), `StateTitle`, `StatePlaying`, `StatePaused`, `StateLifeLost`, `StateLevelDone`, `StateGameOver`, `StateExit` |
| `build.bat` | Person 1 | Builds `MARIO.COM` |

## Build and run

1. Build on Windows (NASM on the PATH): run `build.bat`, or type `nasm mario.asm -o MARIO.COM`. Do not build inside DOSBox: DOS only knows 8.3 file names, so `constants.inc`, `spritedata.inc` and `collision.inc` would not be found.
2. Debug: `afd MARIO.COM`.
3. Run in DOSBox:
   ```
   mount c E:\COAL_Project
   c:
   MARIO.COM
   ```
   Use the folder that holds `MARIO.COM`. Set `cycles=max` in the DOSBox config (or press Ctrl+F12 a few times).

## Controls

| Key | Action |
|-----|--------|
| Left / Right arrow | Move |
| Up / Down arrow | Menu highlight |
| Space | Jump (hold = higher) |
| Left Shift | Run |
| P | Pause / resume |
| Enter | Select, continue |
| Esc | Back to title, exit from the title |

### Debug keys

| Key | Action |
|-----|--------|
| F1 | Time left = 5 |
| F2 | Coins = 99 |
| F3 | Become Super Mario |

### Starting the program

1. Colour test (Enter goes on, Esc exits), then the sprite page (Enter goes on). These prove Modules 2 and 4.
2. The Title screen: Up / Down choose START or EXIT, Enter confirms.

## Memory choices

- `MARIO.COM` uses one 64 KB segment for code, data and stack (`org 100h`).
- DOS gives a .COM program all free memory, so the 64 KB block right after our segment is ours. The frame buffer segment is `CS + 1000h`, stored in `seg_buffer`.
- At start `Start` checks `CS + 1000h + FRAME_PARAS <= word [0002h]` (top of memory, from the PSP). If not, it prints "Not enough memory for the frame buffer." and exits. No INT 21h allocation is needed.
- Every drawing routine writes into the frame buffer. `ShowBuffer` copies it to video memory (`VGA_SEG`) with one `REP MOVSW`.
- `map_original` is never written. `ResetMap` copies it into `map_work` with one `REP MOVSB`.
- `ent_start` has exactly `ENT_MAX` records of `ENT_SIZE` bytes in the `ENT_` layout, so `ResetLevel` can copy it into `ent_table` with one `REP MOVSB` of `ENT_MAX*ENT_SIZE` bytes.

## How one frame runs

`Start` installs the keyboard and timer handlers, sets `game_state` to `ST_TITLE` and then calls `RunState` again and again. `RunState` jumps through `state_table` to the handler of the current state. Every handler draws its frame, calls `ShowBuffer` and waits for the next tick with `WaitTick`.

`StatePlaying` follows Section 5.13:

1. P pauses, Esc goes back to the title.
2. `DebugKeys`, `UpdateHero`, `MoveHeroX`, `MoveHeroY`. A head hit (`head_hit`) calls `TriggerBlock`. A pit (`collision_in_pit`) calls `BeginDeath`.
3. `FollowHero` (camera and left wall).
4. `UpdateEnemies`, `ResolveHeroEnemies`, `UpdateMushroom`, `CollectCoins`, `UpdateBlockFX`.
5. `CountClock` (clock and invulnerability). Time 0 calls `BeginDeath`; `CheckFlag` calls `BeginWin`.
6. Draw: `ClearBuffer`, `DrawMap`, `DrawBlockFX`, `DrawEnemies`, `DrawHero`, `DrawHUD`, `ShowBuffer`, then `WaitTick`.

`StateDying` and `StateWinSeq` run `UpdateGameFlow` (Person 2) and draw the frozen level. The Level-complete screen turns the time left into score (50 per second).

## Timer and keyboard

- The PIT runs at 30 ticks a second (`PIT_DIVISOR`). `TimerISR` adds 1 to `tick_count` every tick and chains to the old INT 08h on 18 of every 30 ticks (`tick_acc`), so the BIOS clock stays right; on the other ticks it sends the EOI itself.
- `KeyboardISR` reads port 60h, ignores the E0h prefix, keeps `key_state` (1 = held) and stores new presses in `key_last`.
- `Cleanup` restores both vectors, sets the PIT back to 18.2 Hz and returns to text mode. `RemoveKeyboard` and `RemoveTimer` do nothing when the handler is not installed, so they are safe on every exit path.

## Game states

The game is a state machine with a jump table indexed by `game_state` (`ST_` constants):

- **TITLE:** start screen. Up / Down move the highlight, Enter on START begins a new game, Enter on EXIT or Esc leaves.
- **PLAYING:** the frame order of Section 5.13 runs. P pauses, Esc goes to the title, a death goes to DYING, the flag goes to WIN SEQUENCE.
- **PAUSED:** the picture stays with "PAUSED" on it, nothing moves. P resumes, Esc goes to the title.
- **DYING:** death animation, then LIFE LOST (lives left) or GAME OVER.
- **LIFE LOST:** world name and lives for about 2 s, then the level restarts.
- **WIN SEQUENCE:** slide down the pole and walk to the castle, then LEVEL COMPLETE.
- **LEVEL COMPLETE:** score, coins, time bonus. Enter goes to the title.
- **GAME OVER:** final score. Enter goes to the title.
- **EXIT:** restore the vectors and text mode, return to DOS.

## Level

60 x 12 tiles (960 pixels):

- **Pits:** columns 28 to 29 and 40 to 42.
- **Pipes:** 2 high at 22 to 23, 3 high at 33 to 34.
- **"?" blocks:** coin at 8, 16 and 46; mushroom at 15 (early) and 45.
- **Bricks:** a group of 3 (12 to 14) and a platform of 4 (36 to 39).
- **Free coins:** 11 (over both pits, on the platform, over both pipes).
- **Enemies:** 4 Goombas and 2 Koopas.
- **End:** 4 stair steps (50 to 53), then the flag pole (rows 2 to 8 of column 57, `FLAG_COL`) on a base block.

The "?" blocks are on row 6 (3 free tiles above the ground), so Mario can hit them from the ground. The brick platform is on row 7, so he can jump onto it.

## Deviations from the manual

- **GetTile outside the map:** above or below the map it returns sky (so pits stay open), left or right of the level it returns ground (so the ends of the level are walls).
- **Flag drawing:** the pole tile on row 2 (`FLAG_ROW_FIRST`) also draws the ball and the flag. It is still tile `T_FLAG`, so the collision is unchanged.
- **Shared variables added to `data.inc`:** `head_hit`, `head_hit_x`, `head_hit_y` (Mario's head hit a tile; `StatePlaying` gives them to `TriggerBlock`).
- **DrawMap does not paint the sky.** `ClearBuffer` paints it first, which is step 9 of the frame order anyway.

## Bonus features

None yet.

## Known limitations

- Pushing against a wall, Mario's speed builds up for a frame before he is put back, so the run picture may show while he pushes.
- Person 2's files keep their own layout (4-space indent) and some of their own constant names (`KB_`, `HERO_`, `STATE_`), defined to the same values as `constants.inc`.
- Mario's collision box for tiles is his full 16-pixel width (Person 2); the enemy and coin tests use the 12-pixel hitbox (`HIT_W`, Person 3).
- If a frame takes longer than one tick (very slow DOSBox setting), the game and the clock slow down together.
- Only one walking picture per enemy; the walk can be animated by mirroring it every few frames.
