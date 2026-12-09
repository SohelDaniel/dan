// place: the graph schema's layout for links that give no direction to flow in. Things that are only "connected"
// (a molecule's bonds, a circuit's wires, friends, roads), or one loop of arrows with no first step (a cycle of
// seasons, of blood, of a cell), have no cause on the left and effect on the right: a row would claim a start and
// an end the script never said. Here position comes from the links alone: things joined stand next to each other,
// things many links apart stand far apart, and a ring is drawn as a ring.
// The method is stress majorization (Gansner, Koren and North 2004, as Graphviz's neato): every pair of things is
// asked to stand as far apart as it is links apart. It starts from a circle in the order the links are walked
// from the first thing declared, and has no randomness: the same script gives the same picture.
#pragma once
#include "geom.hpp"
#include <vector>

namespace place {

struct NetLink { int a, b; bool arrow; }; // between things by index, in declaration order
struct NetInput {
  Rect area;
  std::vector<Vec> size;       // things in declaration order
  std::vector<NetLink> links;
};
struct NetOut {
  std::vector<Vec> centre;
  bool overflow = false;       // drawn closer together than the things' own sizes ask, to fit the area
};

// Do these links give no direction to flow in: there are some, and they are all plain connections, or they are
// arrows that make one loop through everything they join?
bool flowless(int things, const std::vector<NetLink> &links);

NetOut layoutNet(const NetInput &in);

} // namespace place
