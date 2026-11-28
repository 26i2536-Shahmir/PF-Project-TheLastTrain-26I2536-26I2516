#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include <iostream>
using namespace std;
int main() {
    // Player State Primitives
    int playerfloor = 1;
    int playerroom = 1;
    int energy = INITIAL_ENERGY;
    int time = INITIAL_TIME;
    int score = INITIAL_SCORE;
    
    char inventory[MAX_INVENTORY_CAPACITY];
    int inventorycount = 0;
    int emergencytripsleft = 0;

    // Objective State Booleans
    bool objectives[NUM_OBJECTIVES] = { false };

    // Building Connectivity & Entity Parallel Matrices
    char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR] = { 0 };

    const char* mapfile = "data/building.txt";
    const char* initstatefile = "data/initial-state.txt";

    if (!loadbuildingmap(mapfile, horizontalconn, roomentities, entitycounts)) {
            cerr << "Error: Could not load " << mapfile << "\n";
        return 1;
    }

    if (!loadinitialstate(initstatefile, playerfloor, playerroom, energy, time, score,
                          inventory, inventorycount, objectives, emergencytripsleft)) {
            cerr << "Error: Could not load " << initstatefile << "\n";
        return 1;
    }

    cout << "===========================================\n";
    cout << " THE LAST TRAIN - SIMULATION INITIALIZED   \n";
    cout << "===========================================\n";

    runsimulation(playerfloor, playerroom, energy, time, score,
                  inventory, inventorycount, objectives, emergencytripsleft,
                  horizontalconn, roomentities, entitycounts);

    return 0;
}
