# Cataclysm II: what Whales meant it to be, and how we finish it

Whales (the author of the first Cataclysm) started Cataclysm II in 2013 as a
ground-up rewrite with one big difference from Cataclysm 1: a plan for what
"finished" looks like. Whales left it in 2016 as an early alpha. This file sets
down that plan in our words, what exists, what is missing, and how this
branch finishes it. Sources: Whales' development blog
(https://whalesdev.tumblr.com/, 298 posts, read 2026-11-13 through
Tumblr's read API) and the notes in `docs/notes.txt` and `docs/todo.txt`.

## Whales' vision

From "Cataclysm II: An Introduction"
(https://whalesdev.tumblr.com/post/74182114978) and "Long-term plans for
Cataclysm 2" (https://whalesdev.tumblr.com/post/74991567472):

- **A winnable game.** Cataclysm 1 had no long-term goal, and that is
  where both Whales and the players ran out of direction. Cataclysm II has "a
  definitive winning ending", hard to reach, with a sandbox mode for people
  who only want to survive.
- **A finite world: an island.** You wake on a beach beside the wreck of
  your boat, having fled the mainland (`data/help/story.txt`). The island
  has biomes, towns joined by roads, z-levels you can see between.
- **Early game:** the wreck gives you some raw wood, a tool or two, a decent
  melee weapon and a radio. The map is unknown. Find water, food and shelter
  for the night. Beaches and fields are safe-ish, towns hold the goods and
  the zombies.
- **Pressure, not safety** (https://whalesdev.tumblr.com/post/91112281541):
  a faster food clock, scarce food in safe areas, an island that was looted
  when it was evacuated
  (https://whalesdev.tumblr.com/post/77820972042), no experience for
  killing (https://whalesdev.tumblr.com/post/91113197841), never total
  safety even in the wild.
- **Mid game:** four factions (Cultists, Military, Naturalists,
  Scientists; `docs/notes.txt`) and small camps of farmers and bandits.
  Trade, missions, rank, and enemies made by the company you keep.
- **Late and end game:** the factions fight for the Lab at the centre of
  the island. Unlocking it takes power (the Power Plant and the Lab's
  Substation), a passcard (four of them, hidden at set kinds of places) and
  the Control Station. Whoever holds the Lab starts a countdown to their
  faction's victory.
- **The "bad win"** (https://whalesdev.tumblr.com/post/86073588301):
  without joining any faction, build a boat that can survive the high seas
  and get a GPS network working again, and leave the island. "A win of last
  resort", but a win.

## What existed when work stopped (2016-07-01)

World map generation (island, biomes, towns, roads, map bonuses), the
data-driven engine (items, monsters, terrain, furniture, fields, mapgen in
`data/`), z-levels, field effects (fire, smoke), terrain with HP and
smashing, furniture you can drag, tools that send signals to the map (pry,
dig), firearms with a real accuracy model, hunger, thirst, fatigue, pain and
morale, status effects, skills, traits, professions, generated "personal
missions" (eat this, read that) for experience, and the shipwrecked start.

Not there: saving the player (the world's submaps were written to disk, but
"Load Character" was never written), any NPCs or factions, the Lab and its
power and passcards, the boat ending, crafting, and any way to win.

## How this branch finishes it

The finished game Whales described is years of work: four factions of
living NPCs with a strategy layer. We finish it in the order Whales planned
the work, from the beach outwards, so that every release is a whole
game you can play to an end:

1. **Saving and loading** first: a roguelike you cannot leave is not a game.
2. **The early game as Whales wrote it:** the wreck's supplies, the radio, the
   pressing clocks, and guidance for a new player.
3. **The way off the island:** Whales' "bad win" as the first ending. The radio
   gives it a thread to follow: a navigation beacon on the mainland can
   still be heard, and a working GPS unit can find it, so a seaworthy boat
   and a GPS unit get you home.
4. **The Lab:** power, passcards and the Control Station as world content;
   with nobody else contesting it yet, opening the Lab is the good ending.
5. **People:** camps to trade with, then the four factions, their missions
   and their claim on the Lab, as in the notes.

`ROADMAP.md` lists the releases. Choices made where Whales left no design
are recorded below as they are made.

## Choices made where Whales left no design

- **Where the save lives** (2026-11-13): one save per world, in the world's
  own folder beside its map files, `game.sav`. Death deletes it (a
  roguelike, as Whales' introduction says: "death is permanent"). Quitting
  saves.
- **Sleep, healing, starvation** (2026-11-13): the engine counted fatigue
  but had no way to sleep; we added sleep (`$`), slow natural healing
  (faster asleep), and damage from going about six days without food or
  two without water. Whales' blog asks for pressing clocks but sets no
  numbers; these are ours.
- **The way off the island** (2026-11-13): Whales' "bad win" names a boat
  that survives the high seas and a working GPS network. Ours: the wreck of
  the player's own boat lies on the starting beach; the radio from the
  wreck hears an automatic relay at Saltcove, a walled harbour on the
  mainland (our name), that GPS units can still follow when the
  satellites cannot. The boat needs its hull patched (10 wood planks, 60
  nails, a hammer), a mast and sail (2 tarps, 2 ropes, a metal pole), a GPS
  unit, and 8 rations aboard (4 to drink). Victory deletes the save, like
  death.
- **The Lab, cut down to one player** (2026-11-13): Whales' notes have
  five Substations, a Power Plant replacing one of them, four passcards in
  set kinds of places, a Control Station, and factions holding the Lab for
  a countdown. Without factions yet, ours has the Lab at the island's centre
  (`lab.cpp`, `data/mapgen/lab.map`), one Substation beside it, the Power
  Plant at the corner of the island furthest in a random diagonal, and one
  passcard, in the plant's office. Powering the Lab and showing the
  passcard opens the blast door; at the core the player can close "the
  seam" the monsters come through: the Naturalists' victory in the notes
  ("the connection beyond has been severed"), as the player's own good
  ending. The aliens in the Lab are the Chiratia, the game's existing
  otherworldly genus. The radio carries a recorded message from the Lab's
  owners, "Central Research" (our name).
- **Camps before people** (2026-11-13): the engine has no NPCs, and
  Whales' camps are people. Until it does, a camp is a place: a stockade,
  tents, a fire and a trade counter where the camp's trader (named in the
  dialogue, not drawn) deals on account. Prices are in `data/trade.dat`, so
  they can be tuned without code. Camps clear their own ground of monsters.
- **Raiders** (2026-11-13): Whales' long-term plan has "nasty bandits"
  among the camps. Ours are a new monster genus, `raiders` (a raider with
  a blade, a raider gunman who shoots), living in two raider camps whose
  huts hold stolen goods: guns, ammunition, money, medicine, now and then
  a GPS unit. They fight zombies as readily as you.
- **Camp jobs** (2026-11-13): Whales' missions were generated "eat this,
  read that" tasks; the camps add simple fetch jobs ("bring us a first aid
  kit"), listed in `data/trade.dat`, paid in credit and a little
  experience.
- **People as monsters with manners** (2026-11-15): the engine still has no
  NPC class.  People are monsters of six genera (`survivors`, `raiders`,
  `cultists`, `military`, `naturalists`, `scientists`) whose quarrels
  `Monster::is_enemy()` decides in `people.cpp`: neutral to you until you
  give them reason, feuding by faction, the aliens sparing the Cultists'
  own.  Walk into one to talk.  Their names are made up from a short list.
- **The four factions, cut to what one player can feel** (2026-11-15):
  each has one base (shrine, outpost, commune, station) with its own
  people and a counter selling its own stock to members (`data/trade.dat`).
  Joining: the Military and the Naturalists take anyone; the Scientists
  want you to have helped them once, the Cultists twice (Whales' "alien
  infection" test has no alien biology to test yet).  Rank comes from
  errands done (2, 4 and 7), and the rank names are ours.  Feuds: the
  Cultists and the Military against everyone, the Naturalists and the
  Scientists against those two; members of a feuding faction are shot on
  sight, except by the Naturalists, who "welcome them, with suspicion".
  Faction perks beyond the counter (agents, powers, squads) are not in.
- **Errands that send you somewhere** (2026-11-15): five kinds (look over
  a place, clear a raider camp, fetch a supply case left in a town, carry a
  sealed letter to a friendly group, switch a corner Substation on), with
  each faction's own voice.  The target is flagged on the small map.
- **The race for the Lab** (2026-11-15): in story mode each faction gains
  1 to 3 points toward the Lab every dawn, and 5 more for each errand you
  do for the faction you joined; at 100 it takes the Lab (and gets its
  power running).  If it is yours, three days of holding it win the game;
  if it is a rival's, seven days end it, unless you shut the Power Plant
  down to break their hold.  You can also open the Lab yourself and hand
  it to your faction at the core (once you have done four errands for it),
  which starts the same three days.  The notes' faction powers (spawn
  storms, teleports and so on) are told in the endings, not played.
- **The rest of the Lab** (2026-11-15): Whales' four corner Substations
  become three (the Power Plant takes the fourth corner, as in the notes);
  switching them on is errand work and lights the corner.  The four
  passcards: A in an old bunker, C aboard a wrecked ship on a far shore,
  B in a building in the largest town and D in a building anywhere (the
  notes' landing strip, missile silo and hospital are not on the island
  yet).  The Control Station's remote release is needed as well as a
  card.  The Power Plant's office no longer holds a card.
- **Story and sandbox** (2026-11-15): story mode has the race and every
  ending; sandbox mode has no race and no countdowns, can leave the
  factions out, and can make monsters scarcer or commoner.  The boat and
  the seam stay as endings you choose in either mode.  Whales' "survival
  mode" (waves against a defended place) is not in.
- **Gun mods** (2026-11-27): Whales' todo lists them among the item types
  from Cataclysm 1. Ours sit in the gun's contents, one to a slot, and
  only change numbers the engine already had (accuracy, damage, range,
  recoil, magazine, timing, fire modes); recoil, read but never used,
  now makes bursts stray.
- **Hearing** (2026-11-28): Whales left "TODO: Alert monsters" in
  make_sound() and gave his monsters hearing. Ours walk to a sound they
  hear, blunted by distance and walls; people only answer their enemies'
  noise. Running is not a noise, since the player has no running pace.
  With it came the silencer the gun mods had to leave out.
- **Bionics** (2026-11-27): Cataclysm 1's CBMs, also in the todo, and the
  notes' Scientists offering "occasionally bionic powers". Installing is
  self-surgery that can fail, helped by first aid, electronics and an
  operating table; the Scientists sell modules to members. Power uses the
  HUD's Power line, which Whales had laid out and never filled. Thirteen
  modules, ours; removal and bionic malfunctions are not in.
- **The hospital, the landing strip and the missile silo** (2026-11-27):
  the notes' places. Passcard A now goes, per game, to the bunker, the
  hospital or the landing strip, and Passcard B to the missile silo or the
  largest town, as the notes have it (the Underground is not built:
  the engine generates nothing below ground). The hospital stands at the
  edge of the largest town, the landing strip on open fields, the silo as
  far from the towns as fits. The silo is sealed: its missile is scenery.
- **Old saves** (2026-11-15): a world made before the factions has no
  Control Station; its Lab opens as before, and no faction races for it.
