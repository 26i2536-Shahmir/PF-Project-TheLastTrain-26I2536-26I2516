#include "simulator.h"
#include "physics.h"
#include "level.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
using namespace std;
// Modular simulation loop using primitive variables

const int ITEM_WORD_COUNT = 16;
const char* ITEM_WORDS[ITEM_WORD_COUNT] = {"key", "masterkey", "pack", "energy", "toolkit", "fuse", "pass", "liftpass", "medkit", "kit", "card", "trainkey", "carrier", "token", "cat", "passenger"};
const char ITEM_SYMBOLS[ITEM_WORD_COUNT] = {ENT_MASTER_KEY, ENT_MASTER_KEY, ENT_ENERGY_PACK, ENT_ENERGY_PACK, ENT_EMERGENCY_TOOLKIT, ENT_FUSE, ENT_LIFT_PASS, ENT_LIFT_PASS, ENT_MEDICAL_KIT, ENT_MEDICAL_KIT, ENT_EMERGENCY_CARD, ENT_CABINET_TRAIN_KEY, ENT_CAT_CARRIER, ENT_OBSERVATION_TOKEN, ENT_CAT, ENT_PASSENGER};

// prints the change in energy and time depending on movement done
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
            return i;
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

// index of clue in objjective list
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

// return item's symbol after checking if entered text matches item's name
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
            cout << "There is no direct way from here to F" << targetfloor << "-R" << targetroom << ". Type 'exits' to see where you can go. \n";
        return false;
    }

    if(way == CONN_LIFT2 && !canuselift2(currentfloor, targetfloor, lift2operational, emergencytripsleft))
    {
        cout << "Lift 2 is not working. Install the Fuse at the Control Panel and carry\n" << "the Lift Pass, or find the Emergency Access Card for emergency trips.\n";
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
    const char* how = "walk through the door";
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

// calculate energy and time cost for inspect command, prints whether a clue is in the room. If not then prints "nothing of interest".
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
        cout << "The cat will not come by hand. Bring the Cat Carrier and type: use @ \n";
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
        cout << "The cabinet is locked. Find the three clue digits, then type: unlock <code>\n";
    }
    else
    {
        return false;
    }
    return true;
}

// first checks whether the item exists or is in the correct room. Second it calculates change in energy or time if any. Third it removes the collected entity from the room. Fourth it checks objectives and updates score.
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
        printcost(deltaenergy, deltatime);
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
    applyscoredelta(score, points);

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
        cout << "The " << item << " must be used in " << place << ".\n";
        return false;
    }
    return true;
}

// handles every usable item and checks whether it is being used in the correct place.
bool handleusecommand(char itemsymbol, int currentfloor, int currentroom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventorycount, bool objectives[NUM_OBJECTIVES])
{
    bool carried = hasitem(inventory, inventorycount, itemsymbol);
    int points = 0;

    if(itemsymbol == ENT_FUSE)
    {
        bool here = (currentfloor == PANEL_FLOOR && currentroom == PANEL_ROOM);
        if(!canusehere(carried, here, objectives[OBJ_FUSE_INSTALLED], "Fuse", "the Control Room (F3-R4)"))
            return false;
        if(!installfusecontrolpanel(inventory, inventorycount, objectives, score))
            return false;
        points = SCORE_INSTALL_FUSE;
        cout << "You insert the Fuse into the Control Panel. It hums back to life!";
    }
        else if(itemsymbol == ENT_MEDICAL_KIT)
        {
            bool here = (currentfloor == PASSENGER_FLOOR && currentroom == PASSENGER_ROOM);
            if(!canusehere(carried, here, objectives[OBJ_PASSENGER_RESCUED], "Medical Kit", "the First Aid Station (F4-R1)"))
                return false;
            removeitem(inventory, inventorycount, ENT_MEDICAL_KIT);
            objectives[OBJ_PASSENGER_RESCUED] = true;
            points = SCORE_RESCUE_PASSENGER;
            applyscoredelta(score, points);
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

// checks whether the cabinet is already opened, whether the cabinet is even in the room or not, verifies if all the clues are found, and checks if the code is correct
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
    if(objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED])
        return true;
    return energy <= 0 || time <= 0;
}

//victory is checked first
static void updatemissionstatus(int floor, int room, int energy, int time, int& score, const char inventory[MAX_INVENTORY_CAPACITY], int inventorycount, bool objectives[NUM_OBJECTIVES])
{
    objectives[OBJ_LIFT2_ACTIVE] = objectives[OBJ_FUSE_INSTALLED] && hasitem(inventory, inventorycount, ENT_LIFT_PASS);

    bool attrain = (floor == TRAIN_FLOOR && room == TRAIN_ROOM);
    bool alldone = objectives[OBJ_TRAIN_PREPARED] && objectives[OBJ_PASSENGER_RESCUED] && objectives[OBJ_CAT_SECURED];

    if(!objectives[OBJ_MISSION_WON] && alldone && attrain)
    {
        objectives[OBJ_MISSION_WON] = true;
        applyscoredelta(score, SCORE_MISSION_VICTORY);
    }
    if(!objectives[OBJ_MISSION_WON] && (energy <= 0 || time <= 0))
    {
        objectives[OBJ_MISSION_FAILED] = true;
    }
}

static void printhelp()
{
    cout << "Commands:\n" << "  move <room>    go to a connected room, e.g: move F2-R1   (also: go)\n";
    cout << "  inspect     search the room; reveals clue digits   (-1 E, -1 T)\n";
    cout << "  collect <item>    pick up an item, e.g: collect <  or  collect key\n";
    cout << "  use <item>    use a carried item, e.g: use *        (-1 E, -1 T)\n";
    cout << "  unlock <code>    enter the cabinet code in F5-R1\n";
    cout << "  exits    list the rooms you can reach from here\n";
    cout << "  map    show the building map\n";
    cout << "  status    show the dashboard\n";
    cout << "  objectives show the mission checklist\n";
    cout << "  save / load    save or reload the game(./out/savegame.txt)\n";
    cout << "  quit    save the game and leave (resume later)\n";
    cout << "Item words: key pack toolkit fuse pass medkit card carrier token trainkey\n";
    cout << "Move costs: door/stairs -2 E  -1 T, window -3 E  -2 T, lift -4 E  -3T\n";
}

// prints every exit from the room the user is in
static void printexits(int floor, int room, const char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char inventory[MAX_INVENTORY_CAPACITY], int inventorycount, int emergencytripsleft, bool lift2operational)
{
    cout << " Exits:\n";
    for(int f=1; f <= NUM_FLOORS; f++)
    {
        for(int r=1; r <= ROOMS_PER_FLOOR; r++)
        {
            char way = CONN_NONE;
            if(!isdirectlyconnected(floor, room, f, r, horizontalconn, way))
                continue;

            const char* via = "door";
            if(way == CONN_WINDOW)
                via = "window";
            if(way == CONN_LOCKED_DOOR)
                via = "locked door";
            if(way == CONN_STAIRS)
                via = "stairs";
            if(way == CONN_LIFT1)
                via = "Lift 1";
            if(way == CONN_LIFT2)
                via = "Lift 2";
            cout << "  F" << f << "-R" << r << " " << getroomname(f,r) << " - " << via;

            if(!cantraverse(f, r, way, inventory, inventorycount, emergencytripsleft, lift2operational))
            {
                if(way == CONN_LIFT2)
                    cout << " (not working)";
                else 
                    cout << " (needs Master Key)";
            }
            cout << "\n";
        }
    }
}

//  renderdashboard generates a summary after every move
// renderroomdetails generates the current room's number floor number and entities in the room
static void showturnscreen(int floor, int room, int energy, int time, int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventorycount, const bool objectives[NUM_OBJECTIVES], int emergencytripsleft, const char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR -1], const char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], const int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    renderdashboard(floor, room, energy, time, score, inventory, inventorycount, emergencytripsleft);
    renderroomdetails(floor, room, roomentities, entitycounts[floor - 1][room - 1]);
    printexits(floor, room, horizontalconn, inventory, inventorycount, emergencytripsleft, objectives[OBJ_LIFT2_ACTIVE]);
}

//result screen and writes game summary txt file
static void finishgame(int energy, int time, int score, const bool objectives[NUM_OBJECTIVES])
{
    bool victory = objectives[OBJ_MISSION_WON];
    clearscreen();
    if(victory)
    {
        printheader("MISSION COMPLETE - THE LAST TRAIN DEPARTS");
        cout << "Everyone is on board. Victory bonus: +" << SCORE_MISSION_VICTORY << " points\n";
    }
    else
    {
        printheader("MISSION FAILED");
        if(energy <= 0)
            cout << "You ran out of Energy.\n";
        else
            cout << "You ran out of Time.\n";
    }

    renderobjectiveschecklist(objectives);
    cout << "Final score: " << score << " / " << MAX_SCORE << "  Energy: " << energy << "  Time: " << time << "\n";
    cout << "Writing final report to " << SUMMARY_FILE << "\n";
    writegamesummaryreport(SUMMARY_FILE, score, energy, time, objectives, victory);
}

// reads on line and returns false when input ends
static bool readinputline(char line[MAX_LINE_LEN])
{
    line[0] = '\0';
    if(cin.getline(line, MAX_LINE_LEN))
    {
        trimwhitespace(line);
        return true;
    }
    if(cin.eof() || cin.bad())
        return false;
    cin.clear();
    cin.ignore(100000, '\n');
    line[0] = '\0';
    cout << "That input is too long.\n";
    return true;
}

// eg: collect key is split into command "collect" and argument "key"
static void splitcommand(const char* line, char command [MAX_NAME_LEN], char argument[MAX_LINE_LEN])
{
    int i=0, length = 0;
    while(line[i] != '\0' && line[i] != ' ' && line[i] != '\t')
    {
        if(length < MAX_NAME_LEN - 1) 
            command[length++] = line[i];
        i++;
    }
    command[length] = '\0';
    copystring(argument, line+i, MAX_LINE_LEN);
    trimwhitespace(argument);
    tolowercase(command);
    tolowercase(argument);
}

// ask until user types valid starting room
static bool choosestartingroom(int& playerfloor, int& playerroom, const char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], const int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    char line[MAX_LINE_LEN];
    renderasciibuilding(0, 0);
    while(true)
    {
        cout << "\nChoose your starting room (for example F1-R1): ";
        if(!readinputline(line))
            return false;
        
        int floor = 0, room = 0;
        if(!parseroomlabel(line, floor, room) || !isvalidroom(floor, room))
        {
            cout << "Please type a room between F1-R1 and F5-R4.\n";
        }
        else if(!validatestartingroom(floor, room, horizontalconn))
        {
            cout << "That room is cut off from the building (" << countreachablerooms(floor, room, horizontalconn) << "/" << TOTAL_ROOMS << " rooms reachable). Choose another.\n";
        }
        else if(!isstartroomplayable(floor, room, horizontalconn, roomentities, entitycounts))
        {
            cout << "You would be trapped there: the way out needs a key or a lift\n" << "that cannot be reached from that room. Choose another.\n";
        }
        else
        {
            playerfloor = floor;
            playerroom = room;
            return true;
        }
    }
}

// generates the first screen and asks user to enter choice
static bool startsession(int& playerfloor, int& playerroom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventorycount, bool objectives[NUM_OBJECTIVES], int& emergencytripsleft, char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR -1], char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    char line[MAX_LINE_LEN];
    while(true)
    {
        cout << "\n 1. New game \n 2. Resume saved game\n 3. Quit\n Choose 1, 2 or 3: ";
        if(!readinputline(line))
            return false;
        if(stringequals(line, "1"))
        {
            if(validatestartingroom(playerfloor, playerroom, horizontalconn) && isstartroomplayable(playerfloor, playerroom, horizontalconn, roomentities, entitycounts))
            {
                return true;
            }
            return choosestartingroom(playerfloor, playerroom, horizontalconn, roomentities, entitycounts);
        }
        else if(stringequals(line, "2"))
        {
            if(loadgamestatefromfile(SAVE_FILE, playerfloor, playerroom, energy, time, score, inventory, inventorycount, objectives, emergencytripsleft, roomentities, entitycounts))
            {
                cout << "Saved game loaded from " << SAVE_FILE << "\n";
                return true;
            }
            cout << "No usable save file at " << SAVE_FILE << ". Start a new game instead.\n";
        }
        else if(stringequals(line, "3"))
            return false;
        else
        {
            cout << "Please type 1, 2 or 3. \n";
        }
    }
}

// run commands (move, inspect etc) function
static bool rungameaction(const char* command, const char* argument, bool& accepted, int& playerfloor, int& playerroom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventorycount, bool objectives[NUM_OBJECTIVES], int& emergencytripsleft, char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    accepted = false;
    int& roomcount = entitycounts[playerfloor - 1][playerroom - 1]; //itemcount
    char* roomlist = roomentities[playerfloor - 1][playerroom - 1]; // room's item

    if(stringequals(command, "move") || stringequals(command, "go"))
    {
        int floor = 0, room = 0;
        if(!parseroomlabel(argument, floor, room))
        {
            cout << "Type the room like this: move F2-R1\n";
        }
        else
        {
            accepted = handlemovecommand(floor, room, playerfloor, playerroom, energy, time, horizontalconn, inventory, inventorycount, emergencytripsleft, objectives[OBJ_LIFT2_ACTIVE]);
        }
    }
    else if(stringequals(command, "inspect") || stringequals(command, "search"))
    {
        accepted = handleinspectcommand(playerfloor, playerroom, energy, time, roomentities, roomcount, objectives, score);
    }
    else if(stringequals(command, "collect") || stringequals(command, "take"))
    {
        char symbol = itemsymbolfromtext(argument);
        accepted = handlecollectcommand(symbol, playerfloor, playerroom, energy, time, score, roomentities, roomcount, inventory, inventorycount, objectives);
        if(accepted && symbol == ENT_EMERGENCY_CARD)
        {
            emergencytripsleft = EMERGENCY_TRIPS_GRANTED;
            cout << "The card allows " << EMERGENCY_TRIPS_GRANTED << " emergerncy trips on Lift 2.\n";
        }
    }
    else if(stringequals(command, "use"))
    {
        char symbol = itemsymbolfromtext(argument);
        accepted = handleusecommand(symbol, playerfloor, playerroom, energy, time, score, inventory, inventorycount, objectives);
        if(accepted && symbol == ENT_MEDICAL_KIT)
        {
            removeentityat(roomlist, roomcount, findentityindex(roomlist, roomcount, ENT_PASSENGER));
        }
        if(accepted && symbol == ENT_CAT_CARRIER)
        {
            removeentityat(roomlist, roomcount, findentityindex(roomlist, roomcount, ENT_CAT));
        }
    }
    else if(stringequals(command, "unlock"))
    {
        accepted = handleunlockcabinetcommand(argument, playerfloor, playerroom, objectives, score, roomentities, roomcount);
        if(accepted)
        {
            applyresourcedelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            printcost(COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        }
    }
    else
        return false;

    return true;
}

// main function which utilizes every other function to run the game
void runsimulation(int& playerfloor, int& playerroom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventorycount, bool objectives[NUM_OBJECTIVES], int& emergencytripsleft, char horizontalconn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    cout << "Rescue the passenger and the cat. Find the Train key and board the\n " << "train at F5-R2 before your Energy or Time reaches 0.\n";

    // menu
    if(!startsession(playerfloor, playerroom, energy, time, score, inventory, inventorycount, objectives, emergencytripsleft, horizontalconn, roomentities, entitycounts))
    {
        cout << "Goodbye.\n";
        return;
    }
    cout << "Reachability check from F" << playerfloor << "-R" << playerroom << ": " << countreachablerooms(playerfloor, playerroom, horizontalconn) << "/" << TOTAL_ROOMS << " rooms reachable.\n";
    cout << "Type 'help' to see the commands.\n";

    char line[MAX_LINE_LEN], command[MAX_NAME_LEN], argument[MAX_LINE_LEN];
    int turn = 0;
    bool running = true;

    // state file could start with 0 E or T
    updatemissionstatus(playerfloor, playerroom, energy, time, score, inventory, inventorycount, objectives);
    if(checkendconditions(energy, time, objectives))
    {
        finishgame(energy, time, score, objectives);
        running = false;
    }
    else
    {
        showturnscreen(playerfloor, playerroom, energy, time, score, inventory, inventorycount, objectives, emergencytripsleft, horizontalconn, roomentities, entitycounts);
    }

    //one command per round
    while(running)
    {
        cout << "\n>";
        bool inputok = readinputline(line);
        splitcommand(line, command, argument);

        if(!inputok || stringequals(command, "quit") || stringequals(command, "exit"))
        {
            // saves game when leaving
            if(savegamestatetofile(SAVE_FILE, playerfloor, playerroom, energy, time, score, inventory, inventorycount, objectives, emergencytripsleft, roomentities, entitycounts))
            {
                cout << "Game paused and saved to " << SAVE_FILE << ". Goodbye.\n";
            }
            else
            {
                cout << "Could not save to " << SAVE_FILE << " (does the 'out' folder exist?). Goodbye.\n";
            }
            running = false;
        }
        else if(command[0] == '\0')
        {
            //empty line
        }
        else if(stringequals(command, "help"))
        {
            printhelp();
        }
        else if(stringequals(command, "map"))
        {
            renderasciibuilding(playerfloor, playerroom);
        }
        else if(stringequals(command, "status"))
        {
            renderdashboard(playerfloor, playerroom, energy, time, score, inventory, inventorycount, emergencytripsleft);
        }
        else if(stringequals(command, "exits") || stringequals(command, "look"))
        {
            renderroomdetails(playerfloor, playerroom, roomentities, entitycounts[playerfloor - 1][playerroom - 1]);
            printexits(playerfloor, playerroom, horizontalconn, inventory, inventorycount, emergencytripsleft, objectives[OBJ_LIFT2_ACTIVE]);
        }
        else if(stringequals(command, "objectives"))
        {
            renderobjectiveschecklist(objectives);
        }
        else if(stringequals(command, "save"))
        {
            if(savegamestatetofile(SAVE_FILE, playerfloor, playerroom, energy, time, score, inventory, inventorycount, objectives, emergencytripsleft, roomentities, entitycounts))
            {
                cout << "Game saved to " << SAVE_FILE << "\n";
            }
            else
            {
                cout << "Could not save to " << SAVE_FILE << " (does the 'out' folder exist?)\n";
            }
        }
        else if(stringequals(command, "load"))
        {
            if(loadgamestatefromfile(SAVE_FILE, playerfloor, playerroom, energy, time, score, inventory, inventorycount, objectives, emergencytripsleft, roomentities, entitycounts))
            {
                cout << "Saved game loaded. \n";
                showturnscreen(playerfloor, playerroom, energy, time, score, inventory, inventorycount, objectives, emergencytripsleft, horizontalconn, roomentities, entitycounts);
            }
            else
            {
                cout << "No usable save file at " << SAVE_FILE << ". Nothing changed. \n";
            }
        }
        else
        {
            bool accepted = false;
            if(!rungameaction(command, argument, accepted, playerfloor, playerroom, energy, time, score, inventory, inventorycount, objectives, emergencytripsleft, horizontalconn, roomentities, entitycounts))
            {
                cout << "Unknown command. Type 'help' to see the commands.\n";
                continue;
            }
            turn ++;
            updatemissionstatus(playerfloor, playerroom, energy, time, score, inventory, inventorycount, objectives);
            recordauditentry(turn, line, accepted, energy, time, score);

            if(checkendconditions(energy, time, objectives))
            {
                finishgame(energy, time, score, objectives);
                running = false;

            }
            else if(accepted)
            {
                showturnscreen(playerfloor, playerroom, energy, time, score, inventory, inventorycount, objectives, emergencytripsleft, horizontalconn, roomentities, entitycounts);
            }
        }
    }
    clearauditlog(); //frees audit memory
}