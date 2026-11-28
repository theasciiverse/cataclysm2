// selftest.cpp: C2_ITEM_TEST=1 checks gun mods and bionics against the data
// and exits (Asciiverse, 2026), for plain and AddressSanitizer builds.

#include "player.h"
#include "item.h"
#include "globals.h"
#include "attack.h"
#include "enum.h"
#include <cstdio>
#include <sstream>

static int failures = 0;

static void check(bool ok, const char* what)
{
  fprintf(stderr, "%s: %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) {
    failures++;
  }
}

static Item make(const char* name)
{
  Item_type* t = ITEM_TYPES.lookup_name(name);
  if (!t) {
    fprintf(stderr, "FAIL: no item type '%s'\n", name);
    failures++;
  }
  return Item(t);
}

static Item_type_gunmod* mod_type(const char* name)
{
  Item_type* t = ITEM_TYPES.lookup_name(name);
  if (!t || t->get_class() != ITEM_CLASS_GUNMOD) {
    fprintf(stderr, "FAIL: '%s' is not a gun mod\n", name);
    failures++;
    return NULL;
  }
  return static_cast<Item_type_gunmod*>(t);
}

static void gunmod_tests()
{
  Item gun = make("M4A1");
  Item ammo = make("5.56 NATO");
  int cap = gun.get_max_charges();
  gun.ammo = ammo.get_type();
  gun.charges = cap;
  Ranged_attack plain = gun.get_fired_attack();

  check(gun.gunmod_refusal(mod_type("red dot sight")).empty(),
        "a red dot sight fits an M4A1");
  check(!gun.gunmod_refusal(mod_type("shotgun choke")).empty(),
        "a shotgun choke does not fit an M4A1");
  check(!gun.gunmod_refusal(mod_type("laser sight")).empty(),
        "a laser sight does not fit a rifle");

  gun.contents.push_back(make("red dot sight"));
  check(!gun.gunmod_refusal(mod_type("rifle scope")).empty(),
        "one sight at a time");
  gun.contents.push_back(make("extended magazine"));
  gun.contents.push_back(make("compensator"));
  gun.contents.push_back(make("bayonet"));
  gun.contents.push_back(make("match barrel"));
  Ranged_attack modded = gun.get_fired_attack();
  check(gun.get_max_charges() == cap + cap / 2,
        "an extended magazine holds half again as many");
  check(modded.variance.bonus == plain.variance.bonus - 11,
        "sight and barrel tighten the spread");
  check(modded.damage[DAMAGE_PIERCE] == plain.damage[DAMAGE_PIERCE] + 2,
        "a match barrel adds 2 damage");
  check(modded.recoil == plain.recoil - 3, "a compensator takes 3 off recoil");
  check(gun.get_damage(DAMAGE_CUT) == gun.get_type()->damage[DAMAGE_CUT] + 10,
        "a bayonet cuts");
  check(gun.get_gunmods().size() == 5, "five mods on the gun");
  fprintf(stderr, "      M4A1 spread %s -> %s, damage %d -> %d\n",
          plain.variance.str().c_str(), modded.variance.str().c_str(),
          plain.damage[DAMAGE_PIERCE], modded.damage[DAMAGE_PIERCE]);

// Saved and loaded, the mods stay on.
  std::string saved = gun.save_data();
  Item back;
  std::istringstream in(saved);
  check(back.load_data(in) && back.get_gunmods().size() == 5 &&
        back.get_max_charges() == gun.get_max_charges(),
        "mods survive saving and loading");

// A burst conversion kit gives a semi-automatic gun a burst.
  Item pistol = make("M1911");
  int modes = pistol.get_modes().size();
  pistol.contents.push_back(make("burst conversion kit"));
  check(pistol.get_modes().size() == modes + 1, "the burst kit adds a mode");
  pistol.ammo = make(".45 ACP").get_type();
  pistol.charges = 7;
  pistol.advance_fire_mode();
  check(pistol.get_shots_fired() == 3, "and the pistol fires three rounds");

// The last round in a magazine fires (it used to fire nothing).
  Player shooter;
  shooter.weapon = make("Glock 19");
  shooter.weapon.ammo = make("9mm").get_type();
  shooter.weapon.charges = 1;
  Ranged_attack last = shooter.fire_weapon();
  check(last.range > 0 && shooter.weapon.charges == 0,
        "the last round in the magazine is fired");

// Noise (hearing.cpp): a silencer takes most of it off, a brake adds some,
// a crossbow hardly makes any.
  Item glock = make("Glock 19");
  glock.ammo = make("9mm").get_type();
  glock.charges = 5;
  int loud = glock.get_fired_attack().get_noise();
  check(glock.gunmod_refusal(mod_type("silencer")).empty(),
        "a silencer fits a Glock");
  glock.contents.push_back(make("silencer"));
  int quiet = glock.get_fired_attack().get_noise();
  check(loud >= 30 && quiet > 0 && quiet <= loud / 3,
        "a silencer takes most of the noise off");
  check(!glock.gunmod_refusal(mod_type("compensator")).empty(),
        "one muzzle mod at a time");
  Item shotgun = make("Remington 870");
  check(!shotgun.gunmod_refusal(mod_type("silencer")).empty(),
        "no silencer on a shotgun");
  Item rifle = make("M4A1");
  rifle.ammo = make("5.56 NATO").get_type();
  rifle.charges = 5;
  int rifle_noise = rifle.get_fired_attack().get_noise();
  rifle.contents.push_back(make("muzzle brake"));
  check(rifle.get_fired_attack().get_noise() > rifle_noise,
        "a muzzle brake is louder");
  Item xbow = make("crossbow");
  xbow.ammo = make("steel bolt").get_type();
  xbow.charges = 1;
  int bow_noise = xbow.get_fired_attack().get_noise();
  check(bow_noise > 0 && bow_noise < 10, "a crossbow is quiet");
  Ranged_attack spit;
  spit.type = RANGED_ATT_OTHER;
  spit.verb_second = "spit";
  Ranged_attack raider;
  raider.type = RANGED_ATT_OTHER;
  raider.damage[DAMAGE_PIERCE] = 12;
  check(spit.get_noise() == 0 && raider.get_noise() > 20,
        "a gunman's shot is heard, a spit is not");
  check(lookup_sense_type("hearing") == SENSE_SOUND,
        "Whales' \"hearing\" is the sense of sound");
  fprintf(stderr, "      noise: Glock %d, silenced %d, M4A1 %d, crossbow %d\n",
          loud, quiet, rifle_noise, bow_noise);

// Drum magazines refuse handguns; nail guns and crossbows take no mods.
  check(!pistol.gunmod_refusal(mod_type("drum magazine")).empty(),
        "no drum on a pistol");
  Item bow = make("crossbow");
  check(!bow.gunmod_refusal(mod_type("red dot sight")).empty(),
        "no sights on a crossbow");
}

static Item_type_bionic* bionic_type(const char* name)
{
  Item_type* t = ITEM_TYPES.lookup_name(name);
  if (!t || t->get_class() != ITEM_CLASS_BIONIC) {
    fprintf(stderr, "FAIL: '%s' is not a bionic\n", name);
    failures++;
    return NULL;
  }
  return static_cast<Item_type_bionic*>(t);
}

int bionic_install_chance(Player* p, Item_type_bionic* bio, bool table);

static void bionic_tests()
{
  Player p;
  Stats before = p.get_stats_mod();
  int speed = p.get_speed();
  int armor = p.get_armor(DAMAGE_CUT, BODY_PART_TORSO);
  int sight = p.sight_range(1);
  check(p.max_power() == 0, "no power without bionics");

  const char* all[] = { "power storage bionic", "battery port bionic",
    "metabolic interchange bionic", "repair nanobots bionic",
    "subdermal plating bionic", "muscle augmentation bionic",
    "reflex enhancer bionic", "targeting implant bionic",
    "neural coprocessor bionic", "low-light eyes bionic",
    "water filtration bionic", "efficient digestion bionic",
    "adrenal pump bionic", NULL };
  for (int i = 0; all[i]; i++) {
    Item_type_bionic* b = bionic_type(all[i]);
    if (b) {
      check(!b->effect_text.empty(), all[i]);
    }
  }

  p.bionics.push_back(bionic_type("power storage bionic"));
  p.bionics.push_back(bionic_type("battery port bionic"));
  p.bionics.push_back(bionic_type("muscle augmentation bionic"));
  p.bionics.push_back(bionic_type("reflex enhancer bionic"));
  p.bionics.push_back(bionic_type("subdermal plating bionic"));
  p.bionics.push_back(bionic_type("low-light eyes bionic"));
  p.bionics.push_back(bionic_type("water filtration bionic"));
  p.power = 60;
  Stats after = p.get_stats_mod();
  check(p.max_power() == 125, "power storage and battery port hold 125");
  check(after.strength == before.strength + 2, "muscles add 2 strength");
  check(after.dexterity == before.dexterity + 2, "reflexes add 2 dexterity");
  fprintf(stderr, "      speed %d -> %d\n", speed, p.get_speed());
  check(p.get_speed() == speed + 5 - 3, "reflexes +5 and plating -3 speed");
  check(p.get_armor(DAMAGE_CUT, BODY_PART_TORSO) == armor + 4,
        "plating adds 4 cut armour");
  check(p.get_armor(DAMAGE_BASH, BODY_PART_LEFT_FOOT) >= 3,
        "plating covers the feet too");
  check(sight < 6 && p.sight_range(1) == 6, "low-light eyes see 6 in the dark");
  check(p.has_bionic_special("water_filter") &&
        p.has_bionic_special("battery_port") &&
        !p.has_bionic_special("nothing"), "specials");

  std::string saved = p.save_data();
  Player back;
  std::istringstream in(saved);
  check(back.load_data(in) && back.bionics.size() == 7 && back.power == 60,
        "bionics and power survive saving and loading");

  Item_type_bionic* hard = bionic_type("neural coprocessor bionic");
  Item_type_bionic* easy = bionic_type("power storage bionic");
  p.stats.intelligence = 9;     // an ordinary survivor
  back.stats.intelligence = 9;
  int bare = bionic_install_chance(&p, hard, false);
  int table = bionic_install_chance(&p, hard, true);
  check(table > bare, "an operating table helps");
  check(bionic_install_chance(&p, easy, false) > bare, "easier is likelier");
  p.skills.set_level(SKILL_FIRST_AID, 5);
  p.skills.set_level(SKILL_ELECTRONICS, 4);
  check(bionic_install_chance(&p, hard, true) > table, "skill helps");
  fprintf(stderr, "      chances: easy bare %d%%, hard bare %d%%, hard table "
          "%d%%, hard table skilled %d%%\n",
          bionic_install_chance(&back, easy, false), bare, table,
          bionic_install_chance(&p, hard, true));
}

int run_item_selftest()
{
  gunmod_tests();
  bionic_tests();
  fprintf(stderr, "%d failure(s)\n", failures);
  return failures == 0 ? 0 : 1;
}
