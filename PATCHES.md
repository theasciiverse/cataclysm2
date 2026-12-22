# Changes from upstream

This is the Asciiverse packaging of [Cataclysm II](https://github.com/Whales/Cataclysm2)
by Whales, with contributions from Aninimouse, Trevmillion, superninjakiwi,
WeendVidente, Drakasin and others (GPL-3.0, `LICENSE`; `data/motd.txt`
says GPLv3 too). It is Whales' unfinished ground-up rewrite of Cataclysm,
an early alpha, abandoned in 2016. From 0.2.0 (2026-11-13) this branch
continues it toward the finished game Whales planned: `VISION.md` sets out
that plan from Whales' notes and development blog, `ROADMAP.md` the
releases. The alpha as first packaged here is `v0+20140424-av.1`; our
continuation is versioned 0.2.0, 0.3.0 and on (our own game's scheme, since
the changes are now our own work on top of Whales'), 1.0.0 when the plan
is done.

Upstream is the `upstream` remote. The `asciiverse` branch starts from
upstream's `master` at `8635e2ec3f714a7b6549b70cfadd36e38ef8c6b1`
(2016-07-01, "Updating map.cpp", tag `whales-8635e2e`), its full history of
1,430 commits. GitHub's archive of that commit,
`Cataclysm2-8635e2e.tar.gz`, had sha256
`5e5dc894416f8693dde1ba034f3c3f29ff006cc1bf92643deceb1bf5a7d72a66` on
2026-10-17 (GitHub does not promise these archives stay byte-identical;
the commit id is the reference). No fork of it is maintained: of 31 forks,
two have commits of their own (Wad67, 2017, one UI fix-up; mytinylab,
2025, a Windows build), neither taken.

## Known patches (one commit each, their own authors)

- Pull request #55 by keyspace (2017-01-31, never merged; tag `pr55`,
  `pr55.patch` sha256
  `246c4a27bf84bd0601e048d27daf5dd27ede536b5881a132340b08676a6960e9`):
  upstream's last commit was half a change and did not compile; these four
  commits make it build (`const` on two `Sight_map` methods, the
  unfinished `build_tile_sight_map()` closed and declared, a `may_y`
  typo). Their author field is the placeholder `Your Name
  <user@example.com>` from the pull request; each commit message names
  the pull request.
- Pull request #45 by incorpse (2014-04-24, never merged; tag `pr45`,
  `pr45.patch` sha256
  `188cbca03f1a22c91e9f66e342962928f5320198e5d9b3414a623334de2f9f27`):
  the A* pathfinder's array of `Tripoint` with run-time sizes, which clang
  (macOS) refuses, becomes nested vectors. Its third commit, a new
  `time.h` header guard, is left out: upstream made the same change since.

## Bugs fixed (found by running it under AddressSanitizer and UBSan)

- Text wrapping read one past the end of the text (the first screen).
- Every window line was formatted with `vsprintf()` into a fixed buffer
  and then passed to `printw()` as a format a second time: bounded
  `vsnprintf()` and `addstr()` now. Blanked cells were a black `x` on
  black; they are spaces.
- The interface files hold uninitialised vertical alignments saved by the
  editor (156362380 and the like); out-of-range values read as top, which
  is how they were drawn, and elements made in code start aligned.
- Thrown items were cast to a launcher type to read a skill from past the
  end of their item type.
- The skills screen read (and could write) past the 24-entry skill table
  for letters without a skill.
- `list_items()` ("You drop a knife, a hatchet and ...") compared against
  the wrong index while sorting and read past the end of its list.
- A dead monster was deleted before it was erased from the entity pool,
  which reads its uid: a use after free on every death.
- Mapgen checked a chance that is never read for `all_items:` and
  `all_item_group:`; uninitialised, it stopped optimised builds on the
  starting beach with a debug message.
- From the compiler's warnings: melee damage left uninitialised one hit in
  three (and pierce damage rolled against the cut adjustment), ranged
  damage multipliers unset for some hits, an uninitialised item pointer
  when applying an item not carried, `!class == BOOK` accepting any item
  as a book, an unset night light level, and `closedir(NULL)` when a
  folder could not be opened.

## Behaviour

- Folders: `data/` and `cuss/` are looked for beside the program first
  (`/proc/self/exe`, `_NSGetExecutablePath`, `GetModuleFileName`), then in
  the current folder. Worlds are saved in `$XDG_DATA_HOME/cataclysm2`,
  else `~/.local/share/cataclysm2` (`%APPDATA%\cataclysm2` on Windows),
  made on the first run, instead of `./save`. The mapgen files follow the
  data folder (they were read from a fixed `data/mapgen`). `--data-dir`,
  `--cuss-dir` and `--save-dir` still override.
- L: Load Character was never written and quit the program silently; it
  says so in a popup and stays in the menu.
- `<` and `>` moved the player up or down anywhere (a debugging shortcut),
  into the ground; that is `--test` only now.
- Esc answers in 25 ms instead of ncurses' one second (`set_escdelay`).
- **Windows in the console** (since v0.8.1, x64 and ARM64):
  upstream's Windows port draws in a GDI window of its own
  (`catacurse.cpp`). `window.h` and `color.cpp` include it only under
  `CATA_WINCURSE` now, which is never defined, so Windows takes the
  `<curses.h>` path, built against PDCurses, which draws in the console
  as ncurses does in a terminal; no change on Linux or macOS.
  `files.cpp`: removing a world's folder tested `d_type`, which MinGW's
  `dirent` lacks; on Windows it asks `stat()`, as the folder listing in
  the same file already did.

## Packaging (new files)

- `asciiverse/build.sh` builds the game with upstream's Makefile at
  `-j2` (not the interface editor or its test program);
  `asciiverse/package.sh` packs `dist/cataclysm2-<target>.tar.gz`: the
  binary, `data/` (without `termfont` and `FONTDATA`, the Terminus bitmap
  font for upstream's own Windows window, which has no licence notice and
  is not used in a terminal), `cuss/*.cuss` (not the editor's screens),
  `LICENSE`, upstream's `README.md` as `README.upstream.md` and
  `asciiverse/README.txt`. `data_crazy/` and `docs/` are not shipped.
- `asciiverse/win-pdcurses.sh`: PDCurses 3.9 (public domain), pinned by
  its commit, for the Windows build, linked in statically.
- `.github/workflows/release.yml`: static musl Linux in Alpine (x86_64,
  aarch64), macOS (x86_64, arm64, both on the Intel runner with `-arch`),
  and Windows x64 and ARM64 in MSYS2 (UCRT64 gcc, CLANGARM64 clang),
  where `asciiverse/build.sh` compiles the game's sources itself (not
  `catacurse.cpp`, the editor or its test) and links PDCurses
  statically; `asciiverse/package.sh` zips `cataclysm2.exe` there.
- `asciiverse/record/`: the preview driver (`cataclysm2.py`, with
  `rec.py` from the NetBSD games) and `asciiverse/casts/cataclysm2.cast`.
- `.gitignore`: the build folders.

## Ours

- **How to play it, at the top of README.md.** A short note on installing and
  starting it with av, or from a release archive; the original text follows
  unchanged.

## The continuation (0.2.0 on)

### 0.2.0: saving, loading and death

- **Saving and loading** (`savegame.cpp`, new): one save per world,
  `<save dir>/<world>/game.sav`, beside the world's map files: the turn,
  the map's position, the player (stats, skills, traits, needs, missions,
  status effects, chapters read, HP, everything worn and carried) and the
  monsters on the map, written to a temporary file and renamed. The world
  map and every loaded map sector are written with it. L on the first
  screen lists the worlds with a saved game; S saves; Q now asks "Save and
  quit?" (it asked "Commit suicide?" and ended the game); the game saves
  itself every two hours of game time.
- **Every game has a named world.** A new character without a chosen world
  got a nameless one whose map files went into the save folder's root; it
  now gets a random name (the world screen's own generator) and is kept.
  Starting a new character in a world that has a saved game asks first.
- **Death.** Nothing ever ended the game when the player's HP ran out: it
  went negative and play went on. A head or torso at 0 HP now ends it with
  a death screen (days survived, what did it), and deletes the save.
  `Player::last_damage` keeps the cause. `--test` adds a debug command,
  `k`, to test it.
- **Items** keep their contents (a loaded magazine, a bottle's water) when
  saved: `Item::save_data()` never wrote them. Loading never kept an item's
  on/off state (read, then dropped). Copying an item left its HP
  uninitialised, and assigning one did not copy HP or the on/off state.
- `DAYS(x)` in `time.h` was missing its closing bracket (unused until now).
- The start screen (`data/motd.txt`) says what this is and points bug
  reports to our repository; it gave Whales' email and IRC channel and
  called the game "not intended for general release".

### 0.3.0 and 0.4.0: washed ashore, and the way off the island

- **Sleep** (`$`, `survival.cpp`): there was no way to sleep and fatigue
  only grew. Sleep pays it back three times as fast as waking adds it and
  ends when rested (or after twelve hours).
- **Healing and starving**: one HP to each body part every two hours awake
  and every half hour asleep, none when starving or parched; past six days
  without food or two without water the torso takes damage until death.
- **Interruptions**: no activity was ever interrupted. Sleeping, reading
  and the rest now stop when a monster is in sight within 15 tiles (heard
  within 4 when asleep) or when you are hurt.
- **Help in the game** (`?`), and `data/help/interface.txt`, which the help
  menu listed as "Interface Tour" but never existed: the keys, staying
  alive, getting off the island. A first-day guide in the messages.
- **The way off the island** (`escape.cpp`): Whales' "bad win". The wreck
  (new terrain `wrecked boat`) lies on the shipwreck beach; examining it
  shows what it needs and does the work: hull, mast and sail, GPS unit,
  provisions, and then sailing, which ends the game with a victory screen.
  The boat's state is saved. New tools `radio` and `GPS unit` (new tool
  specials `radio` and `gps`); the radio is among the wreck's supplies,
  with a crowbar and batteries; GPS units, tarps and metal poles were
  added to item groups (tarps and poles were in none).
- The HUD clock is in 24-hour time: " PM" did not fit and was cut off.
- Fixes: `Entity::summons_used` and `parent_uid` were never set; a
  precedence slip in `Entity::remove_item()` compared a bool with the uid.

### 0.5.0: the Lab

- **World generation** places the Lab at the centre of the main island,
  its Substation beside it and the Power Plant in one corner
  (`Worldmap::place_lab()`, `lab.cpp`), with new world terrains `lab`,
  `lab substation` and `power plant` (added at the end of
  `world_terrain.dat` so older worlds keep their terrain ids) and their
  maps in `data/mapgen/lab.map`.
- **Machinery** (`lab.cpp`): new terrains `plant control panel`,
  `breaker panel`, `lab blast door` (opened by a signal no tool sends),
  `open blast door` and `lab core`, worked by examining them; a new item,
  `Lab passcard`, in the plant's office. The state is saved. The core
  ends the game with the good ending.
- The radio also picks up the Lab's recorded message.
- `--test` debug commands: `L` puts the machinery around the player with a
  wrench and a passcard, `k` kills the player.

### 0.6.0: survivor camps

- **Camps** (`camp.cpp`, `data/mapgen/camp.map`, `data/trade.dat`): three
  per island, placed by `Worldmap::place_camps()` on field and forest away
  from the Lab's grounds, new world terrain `survivor camp` and terrain
  `trade counter`. Examining the counter trades: sell what the camp takes
  for credit on account (saved with the game), buy food, water, medicine,
  tools and materials.
- The combined text and choices window from the boat (`text_menu()`) is
  shared with the camps.
- **Monsters left off the map** when it moves on stayed in the game, acting
  at positions outside it and piling up the further you travelled. They now
  go back into the world map's population of the tile they were on and
  spawn again when you return (`Game::return_offmap_monsters()`).
- **Camp jobs**: "Ask about work" at a trade counter gives a job from the
  `wants:` lines of `data/trade.dat`; handing the thing over at any camp
  pays the listed credit and 20 experience. Saved with the game.
- **Raiders**: a new genus `raiders` (`raider`, `raider gunman`) in
  `monster_genera.dat` and `monsters.dat`, and two raider camps per island
  (world terrain `raider camp`, its map in `data/mapgen/camp.map`, placed
  with the farming camps), with 4 to 6 raiders each and their loot.
- **Fresh water**: examining a fresh-water tile offers a drink (thirst down
  by 120) or to fill the empty bottles and cans you carry; salt water says
  why not. There was no water on the island but bottled water, so thirst
  killed every long game.
- **A closed terminal saves the game**: SIGHUP (the terminal went away) and
  SIGTERM now save before the game ends, instead of losing everything since
  the last autosave. Every key read goes through `checked_getch()`
  (`window.cpp`, put in place of `getch()` by `window.h`): on a hangup
  signal, or when `getch()` returns ERR and the terminal is gone, it saves
  and exits from whatever screen the game is on. Before, only the main
  loop checked, so a terminal closed under a menu, the help or a prompt
  left the game spinning at full CPU for ever and deaf to a plain kill.
  The signals are installed without SA_RESTART so a waiting key read
  returns at once.
- **Smaller saves**: plain tiles (terrain and HP, nothing on them) are
  written in runs, `Run: <count> <hp> <terrain>`, instead of three lines
  each. A new game's world folder went from 44 MB to 6 MB; older map files
  still load.

### 0.7.0: people and the race for the Lab

- **People** (`people.cpp`): six genera of people in `monster_genera.dat`
  and `monsters.dat` (camp folk, raiders, and the four factions' people).
  `Monster::is_enemy()` (declared in `monster.h`, defined in `people.cpp`)
  decides who fights whom: people are neutral to the player until given
  reason, the factions feud after Whales' notes, the aliens spare the
  Cultists. Walking into a person talks (`Game::player_move()` calls
  `Game::talk_to()`); `danger_near()` no longer counts people who mean no
  harm, so you can sleep in a camp.
- **Factions**: four bases (world terrains `cultist shrine`, `military
  outpost`, `naturalist commune`, `science station`, maps in
  `data/mapgen/factions.map`) placed by `Worldmap::place_factions()`;
  joining, standing, rank, being cast out; each base's trade counter sells
  its faction's stock to members (`<faction> sells:` lines in
  `data/trade.dat`).
- **Errands**: five kinds, generated per giver and saved with the game; new
  items `supply case` and `sealed letter`; the target flagged on the small
  map (`Worldmap::marks`, drawn by `draw_minimap()`).
- **The race for the Lab**: faction progress each dawn
  (`Game::faction_dawn()`), seizure, countdowns, four faction endings and a
  loss (`Game::faction_victory()`, `Game::lab_lost()`), sabotage at the
  Power Plant's panel, and handing the Lab to your faction at the core.
- **The rest of the Lab** (`lab.cpp`, `data/mapgen/factions.map`): corner
  Substations (world terrain `substation`), the bunker and the wrecked ship
  (`bunker`, `derelict`) holding passcards, two more passcards placed in
  towns when their square first loads (`Planted_item`), and the Control
  Station (`control station`, terrain `lab remote switch`), now required
  at the blast door. The Power Plant's office no longer holds a passcard.
- **Story and sandbox mode**, chosen before character creation.
- **Saves** gain `Lab2:`, `Mode:`, `Faction:`, `Errand:` and `Planted:`
  lines; older saves load, with their Lab opening as before.
- **Testing**: test mode's debug menu gains `t` (travel to a named world
  terrain, or `errand`) and `r` (faction trust, money and a week of the
  race; again to end a hold); `C2_WORLDGEN_TEST=N` generates N islands,
  prints what each holds and exits (for AddressSanitizer runs).

### 0.7.1: every island complete, and no hang

- **Generating the island could hang for ever** (Whales' own TODO, "this
  occasionally fails to terminate"): a river's random walk could wander on
  a plateau without reaching the sea. A river now stops after 4000 steps
  (`worldmap_generate.cpp`). Before, about one new island in thirty never
  finished generating.
- **Every island has all its places**: the Lab's Substation could be
  missing (no land exactly two squares off in a straight line), leaving the
  Lab unopenable; it now takes the nearest land square two to fourteen
  away. The faction bases, the wreck and the Control Station relax their
  spacing when an island is crowded. Checked over 150 generated islands
  (`C2_WORLDGEN_TEST`), 50 of them under AddressSanitizer and UBSan.
- The preview recorder answers the story/sandbox question.

### Toward 1.0.0

- **Gun mods** (`gunmod.cpp`, `Item_type_gunmod` in `item_type.cpp`, item
  category `gunmod` in `data/items.dat`): one of the item types from
  Cataclysm 1 that Whales listed as still to come (`docs/todo.txt`).
  Eleven mods (red dot sight, rifle scope, laser sight, bayonet,
  compensator, muzzle brake, shotgun choke, match barrel, extended and drum
  magazines, burst conversion kit), each with a slot and the guns it fits by
  skill. Applying one puts it on a carried gun, into the gun's contents
  (saved as before); unloading a gun takes out its rounds or takes a mod
  off. Mods change accuracy, damage, range, recoil, magazine size, reload
  and fire time, add a fire mode, or add melee damage. They turn up in gun
  shops (`items_gun_accessories`), the Military outpost and its counter,
  and the camps buy the common ones.
- **Recoil**: the launchers' recoil was read from the data but never used.
  In a burst each further round now strays by 4 tenths of a degree plus
  the gun's recoil (with its mods), less half of the shooter's strength
  above 10.
- **Firing** returned a fresh copy of the attack, so the shooter's
  perception and skill bonuses were thrown away, and it emptied the
  magazine before reading the attack, so the last round in a magazine
  fired nothing (`Entity::fire_weapon()`).
- Unloading a gun (`U` on it in the inventory) did nothing.
- **Session log**: `C2_LOG=1` writes `cataclysm2.log` in the save folder
  (any other value is the file to write); gun mods, bursts and the new
  systems below log what they do (`gamelog.cpp`).
- **Testing**: `C2_ITEM_TEST=1` checks gun mods and bionics against the
  data and exits (`selftest.cpp`).
- **Bionics** (`bionics.cpp`, `Item_type_bionic`, item category `bionic`):
  the other Cataclysm 1 item type in Whales' list ("CBMs"). Thirteen
  modules: power storage, battery port, metabolic interchange, repair
  nanobots, subdermal plating, muscle augmentation, reflex enhancer,
  targeting implant, neural coprocessor, low-light eyes, water filtration,
  efficient digestion and an adrenal pump. Applying one is surgery: the
  chance comes from first aid, electronics and intelligence against the
  module's difficulty, and much better beside an operating table (new
  terrain, in the Lab's new medical bay, the Scientists' station and the
  hospitals); failing ruins the module and cuts the torso. Installed
  bionics are saved with the player (`Bionic:` and `Power:` lines; older
  saves load with none). Passive ones add to stats, speed, armour on every
  body part, the hunger and thirst intervals, natural healing and sight in
  the dark, or let you drink sea water; active ones are used from the new
  bionics menu (`p`, `data/keybindings.txt`) for power, which the HUD's
  Power line (there, unused, since Whales' alpha) now shows. The menu
  charges power from batteries through a battery port. Bionics turn up in
  the Lab and hospitals (`items_bionics`), and the Scientists sell some to
  members. Test mode's debug menu gains `B` (every bionic, full power,
  half HP).
- Item data: a bionic's speed is `move_speed:`, since `speed:` is already
  an item's attack speed.
- **The hospital, the landing strip and the missile silo**
  (`Worldmap::place_landmarks()` in `people.cpp`,
  `data/mapgen/landmarks.map`): the notes' remaining places, as new world
  terrains at the end of `world_terrain.dat` (`H`, `A`, `^` on the island
  map). The hospital, at the edge of the largest town, has wards, a
  pharmacy, medical books, an operating theatre with an operating table and
  now and then a bionic; the landing strip a runway, a hangar of tools, a
  tower with radios and GPS units and a wrecked plane; the silo a fenced
  compound, a guardhouse with guns and gun mods, a launch control room and
  the sealed hatch. New terrains `silo hatch`, `launch console`, `wrecked
  plane`, each with a line when examined. All three are scouting errands
  and come up in people's gossip.
- **Passcards A and B** move as the notes say: A to the bunker, the
  hospital or the landing strip, B to the missile silo or the largest
  town, picked for each new game and hidden when the square first loads;
  gossip tells where. The bunker's map no longer holds a card. Saves gain
  a `Places:` line; a save without one gets its card planted in the bunker
  if the bunker's map sector was never made. Checked over 150 generated
  islands, 50 under AddressSanitizer and UBSan, and with a 0.7.1 save.
- **Monsters that hear** (`hearing.cpp`): Whales' `Game::make_sound()`
  only told the player, under the note "TODO: Alert monsters", and his
  monster data gives most creatures `hearing` while the engine called the
  sense `sound`, so none had it (`lookup_sense_type()` now takes both). A
  sound now reaches every monster that hears, losing a point of volume a
  square, 6 more through each solid square on the way and 20 a level; one
  that still hears it, and is not already after something it senses or
  fleeing, sets off for where it came from (less exactly the further off
  it was). People (the camps and the factions) only come for a sound made
  by someone they are hostile to. A monster's own cries don't call the
  others, and you hear no message for your own shots.
- **What makes a noise**: every pull of a gun's trigger (`Ranged_attack`
  gains `noise`, worked out as 20 plus the round's damage, per pellet,
  up to 100; a burst is 5 louder), the monster gunmen's shots, and
  explosions (40 plus half the blast's force). Smashing kept its sound.
  An ammo type may set its own `noise:` (crossbow bolts 3 and 4, nails
  12). A 9mm Glock is heard 40 squares off in the open, an M4A1 64, a
  crossbow 4.
- `Ranged_attack`'s `type` was never set for monster attacks read from
  the data; it starts as `RANGED_ATT_NULL` now.
- Test mode's debug menu gains `N` (noise test): every monster about
  goes, a loaded Glock (with a silencer if asked and there is one) goes
  in your hands, a zombie stands 25 squares east, and you fire one shot
  west. `C2_LOG` records each sound and who comes to it.
- **The silencer**, a muzzle gun mod for handguns, SMGs and rifles: a
  shot is a quarter as loud (a silenced Glock is heard 10 squares off, so
  a zombie 25 away keeps wandering), at a point off recoil and range. Gun
  mods gain `noise:`, a percentage; the muzzle brake's description always
  said it was louder, and now it is (+25%). Silencers are found with the
  other gun mods (gun stores, military caches, the Military's outpost)
  and the Military sells them.
