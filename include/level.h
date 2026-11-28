#ifndef LEVEL_H
#define LEVEL_H

#include "state.h"

// Building & Level Parsing using primitive parallel arrays
const char* getroomname(int floor, int room);
bool loadbuildingmap(const char* filename,
                     char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR]);

bool loadinitialstate(const char* filename,
                      int& playerfloor, int& playerroom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventorycount,
                      bool objectives[NUM_OBJECTIVES], int& emergencytripsleft);

bool validatestartingroom(int startfloor, int startroom,
                          const char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]);

const char* getentityname(char entitysymbol);
bool parseroomlabel(const char* text, int& floor, int& room);
int countreachablerooms(int startfloor, int startroom, const char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]);
bool isstartroomplayable(int startfloor, int startroom, const char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], const int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR]);

#endif // LEVEL_H
