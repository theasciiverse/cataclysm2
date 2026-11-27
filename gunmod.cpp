// gunmod.cpp: gun mods (Asciiverse, 2026).
//
// Whales listed gun modifications among the item types from Cataclysm 1 still
// to come (docs/todo.txt).  Ours are item types of their own (`gunmod` in
// data/items.dat): applied to a gun, a mod goes into the gun's contents and
// changes its accuracy, damage, range, recoil, magazine, fire time or fire
// modes (item.cpp); one mod to a slot.  Unloading a gun takes out its rounds
// or takes a mod off again.

#include "game.h"
#include "player.h"
#include "globals.h"
#include "gamelog.h"
#include <sstream>

int text_menu(std::string text, std::vector<std::string> options);

// The launchers the player has: wielded first, then carried.
static std::vector<Item*> carried_launchers(Player* p)
{
  std::vector<Item*> ret;
  if (p->weapon.is_real() && p->weapon.get_item_class() == ITEM_CLASS_LAUNCHER) {
    ret.push_back(&(p->weapon));
  }
  for (int i = 0; i < p->inventory.size(); i++) {
    if (p->inventory[i].get_item_class() == ITEM_CLASS_LAUNCHER) {
      ret.push_back(&(p->inventory[i]));
    }
  }
  return ret;
}

// Put something taken off a gun in the pack quietly, or at your feet.
static void stow(Game* g, Item it)
{
  Player* p = g->player;
  if (p->current_weight() + it.get_weight() <= p->maximum_weight() &&
      p->current_volume() + it.get_volume() <= p->maximum_volume()) {
    Item* same = it.combines() ? p->ref_item_of_type(it.get_type()) : NULL;
    if (!same || !same->combine_with(it)) {
      p->inventory.push_back(it);
    }
  } else {
    g->map->add_item(it, p->pos);
    g->add_msg("You set %s down; you can't carry it.",
               it.get_name_indefinite().c_str());
  }
}

void Game::install_gunmod(Item it)
{
  if (!it.is_real() || it.get_item_class() != ITEM_CLASS_GUNMOD) {
    return;
  }
  Item_type_gunmod* mod = static_cast<Item_type_gunmod*>(it.get_type());
  std::vector<Item*> guns = carried_launchers(player);
  if (guns.empty()) {
    add_msg("You have no gun to put %s on.", it.get_name_definite().c_str());
    return;
  }
  std::vector<Item*> fit;
  std::string why;
  for (int i = 0; i < guns.size(); i++) {
    std::string no = guns[i]->gunmod_refusal(mod);
    if (no.empty()) {
      fit.push_back(guns[i]);
    } else if (why.empty()) {
      why = no;
    }
  }
  if (fit.empty()) {
    add_msg("%s", why.c_str());
    return;
  }
  Item* gun = fit[0];
  if (fit.size() > 1) {
    std::vector<std::string> names;
    for (int i = 0; i < fit.size(); i++) {
      names.push_back(fit[i]->get_name_full());
    }
    int pick = text_menu("Put the " + mod->get_name() + " on which gun?", names);
    draw_all();
    if (pick < 0) {
      add_msg("Never mind.");
      return;
    }
    gun = fit[pick];
  }
  int gun_uid = gun->get_uid();
  Item taken = player->remove_item_uid(it.get_uid(), 1);
  if (!taken.is_real()) {
    return;
  }
// remove_item_uid() may have moved the inventory about; find the gun again.
  gun = player->ref_item_uid(gun_uid);
  if (!gun) {
    stow(this, taken);
    return;
  }
  taken.count = 1;
  gun->contents.push_back(taken);
  player->use_ap(mod->install_ap);
  add_msg("You attach the %s to your %s.", mod->get_name().c_str(),
          gun->get_name().c_str());
  game_log("gunmod: attached %s to %s (slot %s); capacity %d, fire time %d",
           mod->get_name().c_str(), gun->get_name().c_str(),
           mod->slot.c_str(), gun->get_max_charges(), gun->time_to_fire());
}

void Game::unload_launcher(int uid)
{
  Item* gun = player->ref_item_uid(uid);
  if (!gun || gun->get_item_class() != ITEM_CLASS_LAUNCHER) {
    return;
  }
  std::vector<std::string> options;
  std::vector<int> which;   // -1 for the rounds, else a contents index
  if (gun->charges > 0 && gun->ammo) {
    std::stringstream rounds;
    rounds << "Take out the rounds (" << gun->charges << " " <<
              gun->ammo->get_name() << ")";
    options.push_back(rounds.str());
    which.push_back(-1);
  }
  for (int i = 0; i < gun->contents.size(); i++) {
    if (gun->contents[i].get_item_class() == ITEM_CLASS_GUNMOD) {
      options.push_back("Take off the " + gun->contents[i].get_name());
      which.push_back(i);
    }
  }
  if (options.empty()) {
    add_msg("Your %s is empty and has no mods.", gun->get_name().c_str());
    return;
  }
  int pick = 0;
  if (options.size() > 1) {
    pick = text_menu("Your " + gun->get_name() + ":", options);
    draw_all();
    if (pick < 0) {
      add_msg("Never mind.");
      return;
    }
  }
  if (which[pick] == -1) {
    Item rounds(gun->ammo);
    rounds.charges = gun->charges;
    gun->charges = 0;
    std::string name = gun->get_name();
    player->use_ap(gun->time_to_reload() / 2);
    add_msg("You unload your %s.", name.c_str());
    stow(this, rounds);
    return;
  }
  Item mod = gun->contents[ which[pick] ];
  gun->contents.erase(gun->contents.begin() + which[pick]);
  Item_type_gunmod* mtype = static_cast<Item_type_gunmod*>(mod.get_type());
  player->use_ap(mtype->install_ap);
// A smaller magazine can't hold what was in the bigger one.
  int max = gun->get_max_charges();
  if (gun->charges > max && gun->ammo) {
    Item extra(gun->ammo);
    extra.charges = gun->charges - max;
    gun->charges = max;
    stow(this, extra);
  }
  if (gun->fire_mode >= gun->get_modes().size()) {
    gun->fire_mode = 0;
  }
  add_msg("You take the %s off your %s.", mod.get_name().c_str(),
          gun->get_name().c_str());
  game_log("gunmod: took %s off %s", mod.get_name().c_str(),
           gun->get_name().c_str());
  stow(this, mod);
}
