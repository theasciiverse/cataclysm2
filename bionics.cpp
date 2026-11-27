// bionics.cpp: bionics (Asciiverse, 2026).
//
// Whales listed "CBMs", Cataclysm 1's bionics, among the item types still to
// come (docs/todo.txt), and the notes give the Scientists "occasionally
// bionic powers".  A bionic here is an item type (`bionic` in
// data/items.dat) until it is installed: applying the module is surgery,
// which can fail, and goes far better with first aid and electronics and on
// an operating table (a hospital's, or the Scientists').  Once in, it is part
// of the player (Player::bionics, saved by name): most work all the time
// (stats, speed, armour, hunger, healing, sight, drinking sea water); some
// are used from the bionics menu (p) and cost power, which power storage
// bionics hold and the HUD's Power line shows.  The menu also charges that
// power from batteries, through a battery port.

#include "game.h"
#include "player.h"
#include "globals.h"
#include "gamelog.h"
#include "rng.h"
#include "window.h"
#include "stringfunc.h"
#include <sstream>

int text_menu(std::string text, std::vector<std::string> options);

/**** The player's bionics ****/

int Player::bionic_value(Bionic_value v)
{
  int ret = 0;
  for (int i = 0; i < bionics.size(); i++) {
    ret += bionics[i]->values[v];
  }
  return ret;
}

bool Player::has_bionic_special(std::string special)
{
  for (int i = 0; i < bionics.size(); i++) {
    for (int n = 0; n < bionics[i]->specials.size(); n++) {
      if (bionics[i]->specials[n] == special) {
        return true;
      }
    }
  }
  return false;
}

bool Player::has_bionic(Item_type_bionic* type)
{
  for (int i = 0; i < bionics.size(); i++) {
    if (bionics[i] == type) {
      return true;
    }
  }
  return false;
}

int Player::max_power()
{
  return bionic_value(BIONIC_POWER);
}

/**** Surgery ****/

// An operating table on or beside the player.
static bool near_operating_table(Game* g)
{
  for (int dx = -1; dx <= 1; dx++) {
    for (int dy = -1; dy <= 1; dy++) {
      Tripoint p = g->player->pos + Tripoint(dx, dy, 0);
      if (g->map->get_name(p) == "operating table") {
        return true;
      }
    }
  }
  return false;
}

// Percent chance that installing this goes well.
int bionic_install_chance(Player* p, Item_type_bionic* bio, bool table)
{
  int score = 10 * p->skills.get_level(SKILL_FIRST_AID) +
               5 * p->skills.get_level(SKILL_ELECTRONICS) +
               3 * (p->stats.intelligence - 8);
  if (table) {
    score += 30;
  }
  int chance = 50 + score - 8 * bio->difficulty;
  if (chance < 5) {
    chance = 5;
  } else if (chance > 95) {
    chance = 95;
  }
  return chance;
}

void Game::install_bionic(Item it)
{
  if (!it.is_real() || it.get_item_class() != ITEM_CLASS_BIONIC) {
    return;
  }
  Item_type_bionic* bio = static_cast<Item_type_bionic*>(it.get_type());
  if (player->has_bionic(bio)) {
    add_msg("You already have %s.", bio->get_name().c_str());
    return;
  }
  bool table = near_operating_table(this);
  int chance = bionic_install_chance(player, bio, table);
  std::stringstream text;
  text << "<c=white>Install the " << bio->short_name() << "?<c=/>\n\n" <<
          bio->effect_text << "\n\n" <<
          "It means cutting yourself open " <<
          (table ? "on the operating table" : "without so much as a table") <<
          ", and half an hour under your own knife.  With your skill in " <<
          "first aid and electronics, you judge your chances at <c=yellow>" <<
          chance << "%<c=/>.  If it goes wrong, the module is ruined and so, " <<
          "for a while, are you.";
  if (!table) {
    text << "\n\nAn operating table (a hospital has them) would help a lot.";
  }
  std::vector<std::string> options;
  options.push_back("Go ahead");
  options.push_back("Not now");
  int pick = text_menu(text.str(), options);
  draw_all();
  if (pick != 0) {
    add_msg("You put the %s away.", bio->get_name().c_str());
    return;
  }
  Item taken = player->remove_item_uid(it.get_uid(), 1);
  if (!taken.is_real()) {
    return;
  }
  player->use_ap(30000);    // half an hour
  player->gain_experience(5 * bio->difficulty);    // you learn from it
  int roll = rng(1, 100);
  game_log("bionic: installing %s, chance %d%% (table %d), rolled %d",
           bio->get_name().c_str(), chance, table ? 1 : 0, roll);
  if (roll <= chance) {
    player->bionics.push_back(bio);
    add_msg("<c=ltgreen>The surgery goes well.  The %s is part of you now.<c=/>",
            bio->short_name().c_str());
    if (bio->values[BIONIC_POWER] > 0) {
      add_msg("You can store %d power.  The bionics menu (p) shows it.",
              player->max_power());
    }
    return;
  }
// It went wrong: the module is ruined, and so is the patient, for a while.
  int damage = rng(bio->difficulty * 2, bio->difficulty * 5);
  if (roll > chance + 40) {
    damage += rng(5, 15);    // badly
  }
  add_msg("<c=red>The surgery goes badly wrong.  The %s is ruined.<c=/>",
          bio->short_name().c_str());
  player->take_damage_no_armor(DAMAGE_CUT, damage, "botched surgery",
                               BODY_PART_TORSO);
  game_log("bionic: %s failed, %d damage to the torso",
           bio->get_name().c_str(), damage);
}

/**** The bionics menu ****/

void Game::bionics_menu()
{
  if (player->bionics.empty()) {
    add_msg("You have no bionics.");
    return;
  }
  std::stringstream text;
  text << "<c=white>Your bionics<c=/>   Power: <c=ltblue>" << player->power <<
          "/" << player->max_power() << "<c=/>\n\nAlways at work: ";
  std::vector<std::string> options;
  std::vector<int> which;      // index into bionics, or -1 for batteries
  bool any_passive = false;
  for (int i = 0; i < player->bionics.size(); i++) {
    Item_type_bionic* bio = player->bionics[i];
    if (!bio->active.empty()) {
      std::stringstream opt;
      opt << "Use your " << bio->short_name();
      if (bio->active_cost > 0) {
        opt << " (" << bio->active_cost << " power)";
      } else {
        opt << " (makes power)";
      }
      options.push_back(opt.str());
      which.push_back(i);
    } else {
      text << (any_passive ? ", " : "") << "<c=ltgreen>" <<
              bio->short_name() << "<c=/>";
      any_passive = true;
    }
  }
  if (!any_passive) {
    text << "nothing";
  }
  text << ".";
  if (!options.empty()) {
    text << "\n\nThe others you use:";
  }
  Item* batteries = NULL;
  for (int i = 0; i < player->inventory.size(); i++) {
    Item_type* t = player->inventory[i].get_type();
    if (t && t->get_class() == ITEM_CLASS_AMMO &&
        trim(static_cast<Item_type_ammo*>(t)->ammo_type) == "batteries" &&
        player->inventory[i].charges > 0) {
      batteries = &(player->inventory[i]);
    }
  }
  if (player->has_bionic_special("battery_port") && batteries &&
      player->power < player->max_power()) {
    std::stringstream opt;
    opt << "Charge from your batteries (" << batteries->charges << " left)";
    options.push_back(opt.str());
    which.push_back(-1);
  }
  if (options.empty()) {
    options.push_back("Close");
    which.push_back(-2);
  }
  int pick = text_menu(text.str(), options);
  draw_all();
  if (pick < 0 || which[pick] == -2) {
    return;
  }
  if (which[pick] == -1) {
    int room = player->max_power() - player->power;
    int used = batteries->charges < room ? batteries->charges : room;
    batteries->charges -= used;
    player->power += used;
    if (batteries->charges <= 0) {
      player->remove_item_uid(batteries->get_uid());
    }
    player->use_ap(200);
    add_msg("You plug the batteries into your port: %d power.", used);
    game_log("bionic: charged %d power from batteries, now %d/%d", used,
             player->power, player->max_power());
    return;
  }
  use_bionic(player->bionics[ which[pick] ]);
}

void Game::use_bionic(Item_type_bionic* bio)
{
  if (player->power < bio->active_cost) {
    add_msg("Your %s needs %d power; you have %d.", bio->short_name().c_str(),
            bio->active_cost, player->power);
    return;
  }
  if (bio->active == "repair") {
    bool hurt = false;
    for (int i = 0; i < HP_PART_MAX; i++) {
      if (player->current_hp[i] > 0 &&
          player->current_hp[i] < player->max_hp[i]) {
        hurt = true;
      }
    }
    if (!hurt) {
      add_msg("Your nanobots find nothing to mend.");
      return;
    }
    for (int i = 0; i < HP_PART_MAX; i++) {
      if (player->current_hp[i] > 0) {
        player->heal_damage(8, HP_part(i));
      }
    }
    if (player->pain > 0) {
      player->pain -= player->pain < 10 ? player->pain : 10;
    }
    add_msg("<c=ltgreen>Your nanobots knit your wounds together.<c=/>");
  } else if (bio->active == "metabolism") {
    if (player->power >= player->max_power()) {
      add_msg("Your power is already full.");
      return;
    }
    if (player->hunger >= 360) {
      add_msg("You're too hungry to burn anything more.");
      return;
    }
    int gain = 25;
    if (player->power + gain > player->max_power()) {
      gain = player->max_power() - player->power;
    }
    player->hunger += 30;
    player->power += gain + bio->active_cost;   // it costs nothing to run
    add_msg("Your metabolism burns hot: %d power.", gain);
  } else if (bio->active == "adrenaline") {
    player->add_status_effect(STATUS_STIMULANT, 50, 3);
    add_msg("<c=yellow>Your adrenal pump surges!<c=/>");
  } else {
    add_msg("Your %s does nothing.", bio->short_name().c_str());
    return;
  }
  player->power -= bio->active_cost;
  player->use_ap(100);
  game_log("bionic: used %s, power now %d/%d", bio->get_name().c_str(),
           player->power, player->max_power());
}
