// hearing.cpp: monsters that hear (Asciiverse, 2026).
//
// Whales' Game::make_sound() told the player what they heard and carried the
// note "TODO: Alert monsters"; his monster data gives most creatures
// "hearing" and his Sense_type comment says sound is "semi-blocked by solid
// terrain".  Here a sound reaches every monster with that sense, losing one
// point of volume a square and more through each solid square between; one
// that still hears it, and is not already after something it can sense or
// fleeing, goes to see what made it.  People (the camps and the factions)
// only come for a sound made by someone they are hostile to.

#include "game.h"
#include "monster.h"
#include "map.h"
#include "geometry.h"
#include "rng.h"
#include "gamelog.h"
#include <cstdlib>

// How much a solid square (a wall, a shut door) takes off a sound.
#define SOUND_WALL_LOSS 6
// What going up or down a level takes off.
#define SOUND_LEVEL_LOSS 20

// The volume left of a sound made at (from) by the time it reaches (to).
static int volume_at(Map* map, int volume, Tripoint from, Tripoint to)
{
  int left = volume - rl_dist(from, to);
  if (from.z != to.z) {
    left -= SOUND_LEVEL_LOSS * abs(from.z - to.z);
  }
  if (left <= 0 || !map) {
    return left;
  }
  std::vector<Point> line = line_to(Point(from.x, from.y), Point(to.x, to.y));
// The last point is the hearer's own square.
  for (int i = 0; i + 1 < (int)line.size() && left > 0; i++) {
    Tile* tile = map->get_tile(line[i].x, line[i].y, to.z);
    if (tile && tile->move_cost() == 0) {
      left -= SOUND_WALL_LOSS;
    }
  }
  return left;
}

int Game::alert_hearers(int volume, Tripoint pos, Entity* source)
{
  int coming = 0;
  int map_max = SUBMAP_SIZE * MAP_SIZE - 1;
  for (std::list<Entity*>::iterator it = entities.instances.begin();
       it != entities.instances.end(); it++) {
    Entity* ent = *it;
    if (!ent || ent == source || ent->dead || !ent->is_monster()) {
      continue;
    }
    Monster* mon = static_cast<Monster*>(ent);
    if (!mon->has_sense(SENSE_SOUND)) {
      continue;
    }
    if (rl_dist(mon->pos, pos) >= volume) {
      continue; // Too far to hear, whatever is in between
    }
// Already after something it can sense, or running: a noise won't turn it.
    if (mon->plan.is_active() &&
        (mon->plan.target_entity || mon->plan.goal_type == AIGOAL_FLEE)) {
      continue;
    }
// People don't go running at every bang, only at their enemies'.
    if (mon->is_person() && (!source || !mon->is_enemy(source))) {
      continue;
    }
    int heard = volume_at(map, volume, pos, mon->pos);
    if (heard <= 0) {
      continue;
    }
// The further off, the less sure it is where the sound came from.
    int dist = rl_dist(mon->pos, pos);
    int spread = dist / 8;
    Tripoint target(pos.x + rng(-spread, spread), pos.y + rng(-spread, spread),
                    mon->pos.z);
    if (target.x < 0) target.x = 0;
    if (target.y < 0) target.y = 0;
    if (target.x > map_max) target.x = map_max;
    if (target.y > map_max) target.y = map_max;
    Entity_AI AI = mon->get_AI();
    int attention = AI.attention_span;
    if (attention < 10 + heard / 3) {
      attention = 10 + heard / 3;
    }
    mon->plan.set_target(AIGOAL_ATTACK_ENEMIES, target, attention);
    mon->plan.generate_path_to_target(AI, mon->pos);
    if (mon->plan.is_active()) {
      coming++;
      if (game_log_on()) {
        game_log("hearing: %s at (%d,%d) heard %d at (%d,%d), %d away, "
                 "goes to (%d,%d)", mon->get_name().c_str(), mon->pos.x,
                 mon->pos.y, heard, pos.x, pos.y, dist, target.x, target.y);
      }
    }
  }
  if (game_log_on()) {
    game_log("sound: volume %d at (%d,%d) from %s, %d coming", volume, pos.x,
             pos.y, source ? source->get_name().c_str() : "nothing", coming);
  }
  return coming;
}
