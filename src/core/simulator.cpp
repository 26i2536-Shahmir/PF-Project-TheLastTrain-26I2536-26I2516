#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"

// Modular simulation loop using primitive variables

const int ITEM_WORD_COUNT = 16;
const char* ITEM_WORDS[ITEM_WORD_COUNT] = {"key", "masterkey", "pack", "energy", "toolkit", "fuse", "pass", "liftpass", "medkit", "kit", "card", "trainkey", "carrier", "token", "cat", "passenger"};
const char ITEM_SYMBOLS[ITEM_WORD_COUNT] = {ENT_MASTER_KEY, ENT_MASTER_KEY, ENT_ENERGY_PACK, ENT_ENERGY_PACK, ENT_ENERGY_PACK, ENT_EMERGENCY_TOOLKIT, ENT_FUSE, ENT_LIFT_PASS, ENT_LIFT_PASS, ENT_MEDICAL_KIT, ENT_MEDICAL_KIT, ENT_EMERGENCY_CARD, ENT_CABINET_TRAIN_KEY, ENT_CAT_CARRIER, ENT_OBSERVATION_TOKEN, ENT_CAT, ENT_PASSENGER};

static void printcost(int deltaenergy, int deltatime)
{
    cout << " [Energy ";
    if(deltaenergy > 0)
        cout << "+";
    cout << deltaenergy << ", Time ";
    if(deltatime > 0)
        cout << "+";
    cout << deltatime << "]\n";

}

//position of a symbol in one room's item list
static int findentityindex(const char entities[MAX_ENTITIES_PER_ROOM], int entitycount, char symbol)
{
    for(int i = 0; i < entitycount && i < MAX_ENTITIES_PER_ROOM; i++)
    {
        if(entities[i] == symbol)
            return 1;
    }
    return -1;
}

// removes item at the index and slides everything left
static void removeentityat(char entities[MAX_ENTITIES_PER_ROOM], int& entitycount, int index)
{
    if(index < 0 || index >= entitycount || entitycount > MAX_ENTITIES_PER_ROOM)
        return;
    for(int i = index; i < entitycount - 1; i++)
        entities[i] = entities[i + 1];

    entitycount--;
    entities[entitycount] = ENT_NONE;
}


static int clueobjectiveindex(char symbol)
{
    if(symbol == ENT_CLUE_4)
        return OBJ_CLUE_4;
    if(symbol == ENT_CLUE_2)
        return OBJ_CLUE_2;
    if(symbol == ENT_CLUE_7)
        return OBJ_CLUE_7;

    return -1;
}

static char itemsymbolfromtext(const char* text)
{
    if(stringlength(text) == 1)
        return text[0];
    for(int i = 0; i < ITEM_WORD_COUNT; i++)
    {
        if(stringequals(text, ITEM_WORDS[i]))
            return ITEM_SYMBOLS[i];
    }
    return ENT_NONE;
}

// if move rejected nothing changes
bool handlemovecommand(int targetfloor, int targetroom, int& currentfloor, int& currentroom, int& energy, int& time, const char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char inventory[MAX_INVENTORY_CAPACITY], int inventorycount, int& emergencytripsleft, bool lift2operational)
{
    if(!isvalidroom(targetfloor, targetroom))
    {
        cout << "That room does not exist. Rooms are F1-R1 to F5-R4. \n";
        return false;
    }
    if(targetfloor == currentfloor && targetroom == currentroom)
    {
        cout << "You are already in that room. \n";
        return false;
    }

    char way = CONN_NONE;
    if(!isdirectlyconnected(currentfloor, currentroom, targetfloor, targetroom, horizontalconn, way))
    {
        if(way == CONN_SOLID_WALL)
            cout << "A solid wall blocks the way. There is no passage here. \n";
        else
            cout << "There is no direct way from here to F" << targetfloor << "-R" << targetroom << ". Type 'exists' to see where you can go. \n";
        return false;
    }

    if(way == CONN_LIFT2 && !canuselift2(currentfloor, targetfloor, lift2operational, emergencytripsleft))
    {
        cout << "Lift 2 is not working. Install the Fuse at the Control Panel and carry\n" << "the Lift Pass, or fine the Emergency Access Card for emergency trips.\n";
        return false;
    }
    if(!cantraverse(targetfloor, targetroom, way, inventory, inventorycount, emergencytripsleft, lift2operational))
    {
        cout << "The door is locked. You need the Master Key. \n";
        return false;
    }

    //cost and message for door or staris
    int deltaenergy = COST_MOVE_ORDINARY_ENERGY;
    int deltatime = COST_MOVE_ORDINARY_TIME;
    const char* how = "wall through the door";
    if(way == CONN_WINDOW)
    {
        deltaenergy = COST_MOVE_WINDOW_ENERGY;
        deltatime = COST_MOVE_WINDOW_TIME;
        how = "climb through the window";
    }
    else if(way == CONN_LIFT1 || way == CONN_LIFT2)
    {
        deltaenergy = COST_MOVE_LIFT_ENERGY;
        deltatime = COST_MOVE_LIFT_TIME;;
        if(way == CONN_LIFT1)
            how = "ride lift 1";
        else
            how = "ride lift 2";
    }
    else if(way == CONN_STAIRS)
    {
        how = "take the stairs";
    }
    else if(way == CONN_LOCKED_DOOR)
    {
        how = "unlock the door with the Master Key and walk through";
    }

    // before lift 2 is repaired, each ride uses one emergency trip
    if(way == CONN_LIFT2 && !lift2operational)
    {
        emergencytripsleft--;
        cout << "Emergency Access Card used. Emergency trips left: " << emergencytripsleft << "\n";
    }

    // movement
    currentfloor = targetfloor;
    currentroom = targetroom;
    applyresourcedelta(energy, time, deltaenergy, deltatime);
    cout << "You " << how << " to F" << currentfloor << "-R" << currentroom << " (" << getroomname(currentfloor, currentroom) << ").";
    printcost(deltaenergy, deltatime);
    return true;

}

bool handleinspectcommand(int currentfloor, int currentroom, int& energy, int& time, const char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entitycount, bool objectives[NUM_OBJECTIVES], int& score)
{
    if(!isvalidroom(currentfloor, currentroom) || entitycount < 0 || entitycount > MAX_ENTITIES_PER_ROOM)
    {
        return false;
    }
    applyresourcedelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    cout << "You search the " << getroomname(currentfloor, currentroom) << ".";
    printcost(COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    if(entitycount == 0)
        cout << " Nothing of interest.\n";
    for(int i=0; i < entitycount; i++)
    {
        char symbol = roomentities[currentfloor - 1][currentroom - 1][i];
        int clue = clueobjectiveindex(symbol);
        if(clue < 0)
            cout << "  - " << getentityname(symbol) << " [" << symbol << "]\n";
        else if(objectives[clue])
            cout << "  - Clue digit " << symbol << " (already noted)\n";
        else
        {
            objectives[clue] = true;
            applyscoredelta(score, SCORE_CLUE_FOUND);
            cout << "  * You discover a clue digit: " << symbol << "  (+" << SCORE_CLUE_FOUND << " points)\n";
        }
    }
    return true;
}

// things that cant be picked up
static bool cannotpickup(char symbol, const bool objectives[NUM_OBJECTIVES])
{
    if(symbol == ENT_CAT)
    {
        cout << "The can will not come by hand. Bring the Cat Carrier and type: use @ \n";
    }
    else if(symbol == ENT_PASSENGER)
    {
        cout << "The passenger is injured. Bring the Medical Kit and type: use %\n";
    }
    else if(symbol == ENT_CONTROL_PANEL)
    {
        cout << "The Control Panel is fixed to the wall. Install the Fuse with: use *\n";
    }
    else if(symbol == ENT_CLUE_4 || symbol == ENT_CLUE_2 || symbol == ENT_CLUE_7)
    {
        cout << "Clue digits cannot be carried. Type 'inspect' to read them.\n";
    }
    else if(symbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "The cabinet is locked. Find the three clue digits, the type: unlock <code>\n";
    }
    else
    {
        return false;
    }
    return true;
}

bool handlecollectcommand(char itemsymbol, int currentfloor, int currentroom, int& energy, int& time, int& score, char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entitycount, char inventory[MAX_INVENTORY_CAPACITY], int& inventorycount, bool objectives[NUM_OBJECTIVES])
{
    if(!isvalidroom(currentfloor, currentroom) || entitycount < 0 || entitycount > MAX_ENTITIES_PER_ROOM)
    {
        return false;
    }
    char* entities = roomentities[currentfloor - 1][currentroom - 1];
    int index = findentityindex(entities, entitycount, itemsymbol);
    if(itemsymbol == ENT_NONE || index < 0)
    {
        cout << "That item is not in this room. \n";
        return false;
    }
    if(cannotpickup(itemsymbol, objectives))
        return false;

    if(itemsymbol == ENT_ENERGY_PACK || itemsymbol == ENT_EMERGENCY_TOOLKIT || itemsymbol == ENT_OBSERVATION_TOKEN)
    {
        int deltaenergy = 0, deltatime = 0;
        if(itemsymbol == ENT_ENERGY_PACK)
            deltaenergy = BONUS_ENERGY_PACK;
        if(itemsymbol == ENT_EMERGENCY_TOOLKIT)
            deltaenergy = BONUS_EMERGENCY_TOOLKIT;
        if(itemsymbol == ENT_OBSERVATION_TOKEN)
            deltatime = BONUS_OBSERVATION_TOKEN;

        removeentityat(entities, entitycount, index);
        applyresourcedelta(energy, time, deltaenergy, deltatime);
        cout << "You use the " << getentityname(itemsymbol) << " immediately.";
        printcout(deltaenergy, deltatime);
        return true;
    }
    if(!additem(inventory, inventorycount, itemsymbol))
    {
        cout << "Your inventory is full.\n";
        return false;
    }
    removeentityat(entities, entitycount, index);
    applyresourcedelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    const char* name = getentityname(itemsymbol);
    int points = 0;
    if(itemsymbol == ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY])
    {
        objectives[OBJ_MASTER_KEY] = true;
        points = SCORE_KEY_COLLECT;
    }
    else if(itemsymbol == ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS])
    {
        objectives[OBJ_LIFT_PASS] = true;
        points = SCORE_LIFT_PASS;
    }
    else if(itemsymbol == ENT_CABINET_TRAIN_KEY)
    {
        name = "Train Key";
        if(!objectives[OBJ_TRAIN_KEY])
        {
            objectives[OBJ_TRAIN_KEY] = true;
            points = SCORE_TRAIN_KEY;
        }
    }
    else if(itemsymbol == ENT_FUSE)
    {
        objectives[OBJ_FUSE_COLLECTED] = true;
    }
    else if(itemsymbol == ENT_CAT_CARRIER)
    {
        objectives[OBJ_CAT_CARRIER] = true;
    }
    applyresourcedelta(score, points);

    cout << "You pick up the " << name << ".";
    if(points > 0)
        cout << " (+" << points << " points)";
    printcost(COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
    return true;
}

//every "use" needs: item, job not done and right room.
static bool canusehere(bool carried, bool rightroom, bool alreadydone, const char* item, const char* place)
{
    if(!carried) 
    {
        cout << "You are not carrying the " << item << ".\n";
        return false;
    }
    if(alreadydone)
    {
        cout << "That is already done.\n";
        return false;
    }
    if(!rightroom)
    {
        cout << "The " << item " must be used in " << place << ".\n";
        return false;
    }
    return true;
}

bool handleusecomannd(char itemsymbol, int currentfloor, int currentroom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventorycount, bool objectives[NUM_OBJECTIVES])
{
    bool carried = hasitem(inventory, inventorycount, itemsymbol);
    int points = 0;

    if(itemsymbol == ENT_FUSE)
    {
        bool here = (currentfloor == panel_floor && currentroom == panel_room);
        if(!canusehere(carried, here, objectives[OBJ_FUSE_INSTALLED], "Fuse", "the Control Room (F3-R4)"))
            return false;
        if(!installfusecontrolpanel(inventory, inventorycount, objectives, score))
            return false;
        points = SCORE_INSTALL_FUSE;
        cout << "You insert the Fuse into the Control Pnael. It hums back to life!";
    }
        else if(itemsymbol == ENT_MEDICAL_KIT)
        {
            bool here = (currentfloor == PASSENGER_FLOOR && currentroom == PASSENGER_ROOM);
            if(!canusehere(carried, here, objectives[OBJ_PASSENGER_RESCUED], "Medical Kit", "the First Aid Station (F4-R1)"))
                return false;
            removeitem(inventory, inventorycount, ENT_MEDICAL_KIT);
            removeitem(inventory, inventorycount, ENT_MEDICAL_KIT);
            objectives[OBJ_PASSENGER_RESCUSED] = true;
            points = SCORE_RESCURE_PASSENGER;
            applyresourcedelta(score, points);
            cout << "You treat the injured passenger. The passenger is rescued!";
        }
        else if(itemsymbol == ENT_CAT_CARRIER)
        {
            bool here = (currentfloor == CAT_FLOOR && currentroom == CAT_ROOM);
            if(!canusehere(carried, here, objectives[OBJ_CAT_SECURED], "Cat Carrier", "the Animal Room (F3-R3)"))
                return false;
            objectives[OBJ_CAT_SECURED] = true;
            points = SCORE_SECURE_CAT;
            applyscoredelta(score, points);
            cout << "The cat climbs into the carrier. The cat is secured!";
        }
        else if(itemsymbol == ENT_CABINET_TRAIN_KEY)
        {
            bool here = (currentfloor == TRAIN_FLOOR && currentroom == TRAIN_ROOM);
            if(!canusehere(carried, here, objectives[OBJ_TRAIN_PREPARED], "Train Key", "the Train Boarding Platform (F5-R2)"))
                return false;
            objectives[OBJ_TRAIN_PREPARED] = true;
            points = SCORE_PREPARE_TRAIN;
            applyscoredelta(score, points);
            cout << "You start the train with the Train Key. The train is prepared!";
        }
        else if(itemsymbol == ENT_MASTER_KEY || itemsymbol == ENT_LIFT_PASS || itemsymbol == ENT_EMERGENCY_CARD)
        {
            cout << "The " << getentityname(itemsymbol) << " works automatically when you move. Just use 'move'.\n";
            return false;
        }
        else
        {
            cout << "You cannot use that. Usable items: Fuse [*], Medical Kit[%], Cat Carrier [@], Train key[^].\n";
            return false;
        }

        applyresourcedelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        cout << " (+" << points << " points)";
        printcost(COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
}

bool handleunlockcabinetcommand(const char* code, int currentfloor, int currentroom, bool objectives[NUM_OBJECTIVES], int& score, char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entitycount)
{
    if(code == nullptr || !isvalidroom(currentfloor, currentroom))
        return false;
    const char* entities = roomentities[currentfloor - 1][currentroom - 1];

    if(objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "The cabinet is already open.\n";
        return false;
    }
    if(findentityindex(entities, entitycount, ENT_CABINET_TRAIN_KEY) < 0)
    {
        cout << "There is no cabinet in this room.\n";
        return false;
    }
    if(!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7])
    {
        cout << "You have not found all three clue digits yet, so the keypad stays locked.\n";
        return false;
    }
    if(!verifycabinetcode(code, objectives))
    {
        cout << "Wrong code. The cabinet stays locked.\n";
        return false;
    }
    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyscoredelta(score, SCORE_CABINET_UNLOCK);
    cout << "The cabinet clicks open. The Train Key is inside. (+" << SCORE_CABINET_UNLOCK << " points)";
    return true;
}

bool checkendconditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
    if(objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSIONS_FAILED])
}