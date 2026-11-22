#ifndef VIEWER_IFACE_H
#define VIEWER_IFACE_H

#include "state.h"

// Terminal Visualization using primitive variables
void renderdashboard(int playerfloor, int playerroom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventorycount,
                     int emergencytripsleft);

void renderroomdetails(int floor, int room,
                       const char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entitycount);

void renderasciibuilding(int playerfloor, int playerroom);
void renderobjectiveschecklist(const bool objectives[NUM_OBJECTIVES]);

#endif // VIEWER_IFACE_H
