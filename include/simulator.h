#ifndef SIMULATOR_H
#define SIMULATOR_H

#include "state.h"

// Lifecycle controllers using primitive variables
void runsimulation(int& playerfloor, int& playerroom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventorycount,
                   bool objectives[NUM_OBJECTIVES], int& emergencytripsleft,
                   char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR]);

bool handlemovecommand(int targetfloor, int targetroom,
                       int& currentfloor, int& currentroom,
                       int& energy, int& time,
                       const char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventorycount,
                       int& emergencytripsleft, bool lift2operational);

bool handleinspectcommand(int currentfloor, int currentroom,
                          int& energy, int& time,
                          const char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entitycount,
                          bool objectives[NUM_OBJECTIVES], int& score);

bool handlecollectcommand(char itemsymbol, int currentfloor, int currentroom,
                          int& energy, int& time, int& score,
                          char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entitycount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventorycount,
                          bool objectives[NUM_OBJECTIVES]);

bool handleusecommand(char itemsymbol, int currentfloor, int currentroom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventorycount,
                      bool objectives[NUM_OBJECTIVES]);

bool handleunlockcabinetcommand(const char* code, int currentfloor, int currentroom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entitycount);

bool checkendconditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]);

#endif // SIMULATOR_H
