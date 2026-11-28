#ifndef LOGGER_H
#define LOGGER_H

#include "state.h"

// State Persistence using primitive variables
bool savegamestatetofile(const char* filename,
                         int playerfloor, int playerroom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventorycount,
                         const bool objectives[NUM_OBJECTIVES], int emergencytripsleft,
                         const char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR]);

bool loadgamestatefromfile(const char* filename,
                           int& playerfloor, int& playerroom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventorycount,
                           bool objectives[NUM_OBJECTIVES], int& emergencytripsleft,
                           char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR]);

void writegamesummaryreport(const char* filename,
                            int score, int remainingenergy, int remainingtime,
                            const bool objectives[NUM_OBJECTIVES], bool victory);
            
void recordauditentry(int turn, const char* command, bool accepted, int energy, int time, int score);
void clearauditlog();
#endif // LOGGER_H
