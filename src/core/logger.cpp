#include "logger.h"
#include "util.h"
#include "level.h"
#include "physics.h"
#include <fstream>
#include <iomanip>
#include <iostream>
using namespace std;
// File persistence for savegame.txt and game_summary.txt using primitive variables


const char SAVE_HEADER[] = "THE_LAST_TRAIN_SAVE";
const int SAVE_VERSION = 1;


static char** auditlines = nullptr;
static int auditcount = 0;
static int auditcapacity = 0;
static int auditaccepted = 0;
static int auditrejected = 0;

// creates space in the line array for null
static void addtext(char line[MAX_LINE_LEN], int& pos, const char* text)
{
    for(int i = 0; text[i] != '\0' && pos < MAX_LINE_LEN - 1; i++)
    {
        line[pos++] = text[i];
    }
    line[pos] = '\0';
}

// it converts integer digits into character digits for storing in a char array
static void addnumber(char line[MAX_LINE_LEN], int& pos, int number)
{
    if(number < 0) 
        number = 0;
    int divisor = 1;
    while(number/divisor >= 10)
    {
        divisor *= 10;
    }
    while(divisor > 0 && pos < MAX_LINE_LEN - 1)
    {
        line[pos++] = char('0' + number / divisor);
        number = number % divisor;
        divisor = divisor / 10;
    }
    line[pos] = '\0';
}

// upon reaching 16 lines it doubles the dynamic memory to increase its capacity
static void growauditlog()
{
    int newcapacity;
    if(auditcapacity == 0)
        newcapacity = 16;
    else
        newcapacity = auditcapacity * 2;

    char** bigger = new char*[newcapacity];
    for(int i=0; i<auditcount; i++)
    {
        bigger[i] = auditlines[i];
    }
    delete[] auditlines;
    auditlines = bigger;
    auditcapacity = newcapacity;
}

// remembers the commands for showing summary at end
void recordauditentry(int turn, const char* command, bool accepted, int energy, int time, int score)
{
    if(command == nullptr)
        return;
    if(auditcount == auditcapacity)
        growauditlog();

    // line building
    char line[MAX_LINE_LEN];
    int pos = 0;
    line[0] = '\0';
    addtext(line, pos, "#");
    addnumber(line, pos, turn);
    addtext(line, pos, " ");
    addtext(line, pos, command);

    if(accepted)
        addtext(line, pos, " | OK | E=");
    else
        addtext(line, pos, " | REJECTED | E=");

    addnumber(line, pos, energy);
    addtext(line, pos, " T=");
    addnumber(line, pos, time);
    addtext(line, pos, " S=");
    addnumber(line, pos, score);

    // Make a copy as long as the line

    auditlines[auditcount] = new char[pos + 1];
    copystring(auditlines[auditcount], line, pos + 1);
    auditcount++;

    if(accepted)
        auditaccepted++;
    else
        auditrejected++;
}

// frees dynamic memory
void clearauditlog()
{
    for(int i=0; i < auditcount; i++)
    {
        delete[] auditlines[i];
    }
    delete[] auditlines;
    auditlines = nullptr;
    auditcount = auditcapacity = auditaccepted = auditrejected = 0;
}

// saves game state before exit, doesnt run the error lines. 
bool savegamestatetofile(const char* filename, int playerfloor, int playerroom, int energy, int time, int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventorycount, const bool objectives[NUM_OBJECTIVES], int emergencytripsleft, const char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], const int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    // never writes something that cant be loaded back

    if(filename == nullptr || !isvalidroom(playerfloor, playerroom))
        return false;
    if(inventorycount < 0  || inventorycount > MAX_INVENTORY_CAPACITY)
        return false;

    ofstream file(filename);
    if(!file.is_open())
        return false;

    file << SAVE_HEADER << " " << SAVE_VERSION << "\n";
    file << "PLAYER " << playerfloor << " " << playerroom << "\n";
    file << "ENERGY " << energy << "\n";
    file << "TIME " << time << "\n";
    file << "SCORE " << score << "\n";
    file << "EMERGENCY_TRIPS " << emergencytripsleft << "\n";

    file << "INVENTORY " << inventorycount;
    for(int i=0; i < inventorycount; i++) 
        file << " " << inventory[i];
    file << "\n";

    file << "OBJECTIVES";
    for(int i=0; i < NUM_OBJECTIVES; i++)
    {
        file << " " << objectives[i];
    }
    file << "\n";

    for(int f=0; f < NUM_FLOORS; f++)
    {
        for(int r=0; r < ROOMS_PER_FLOOR; r++)
        {
            int count = clampint(entitycounts[f][r], 0, MAX_ENTITIES_PER_ROOM);
            file << "ROOM " << (f+1) << " " << (r+1) << " " << count;
            for(int e=0; e < count; e++) 
            {
                file << " " << roomentities[f][r][e];
            }
            file << "\n";
        }
    }
    file << "END\n";
    return file.good();
}

// reading the save file back in the order it was written

static bool expectword(ifstream& file, const char* expected)
{
    char word[MAX_NAME_LEN];
    word[0] = '\0';
    file >> setw(MAX_NAME_LEN) >> word; // setw is used so its never more than the array can hold
    return !file.fail() && stringequals(word, expected);
}

// reads label name and checks the number if it is in the range
static bool readlabelledint(ifstream& file, const char* label, int minval, int maxval, int& value)
{
    if(!expectword(file, label))
        return false;
    file >> value;
    return !file.fail() && value >= minval && value <= maxval;
}

// reads incorrect or unknown symbols if in file
static bool readsymbols(ifstream& file, char* dest, int count)
{
    for(int i=0; i < count; i++)
    {
        char symbol = ENT_NONE;
        file >> symbol; // skips spaces
        if(file.fail() || stringequals(getentityname(symbol), "Unknown"))
            return false;
        dest[i] = symbol;
    }
    return true;
}

// loads save file back 
bool loadgamestatefromfile(const char* filename, int& playerfloor, int& playerroom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventorycount, bool objectives[NUM_OBJECTIVES], int& emergencytripsleft, char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entitycounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    if(filename == nullptr)
        return false;
    ifstream file(filename);
    if(!file.is_open())
        return false;

    int tfloor = 0, troom=0, tenergy = 0, ttime = 0, tscore = 0, ttrips = 0, tcount = 0, version = 0;
    char tinventory[MAX_INVENTORY_CAPACITY];
    bool tobjectives[NUM_OBJECTIVES];
    char tentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int tcounts[NUM_FLOORS][ROOMS_PER_FLOOR];
    
    for(int i=0; i < MAX_INVENTORY_CAPACITY; i++)
    {
        tinventory[i] = ENT_NONE;
    }

    if(!readlabelledint(file, SAVE_HEADER, SAVE_VERSION, SAVE_VERSION, version))
        return false;
    if(!expectword(file, "PLAYER"))
        return false;

    file >> tfloor >> troom;
    if(file.fail() || !isvalidroom(tfloor, troom))
        return false;

    if(!readlabelledint(file, "ENERGY", 1, MAX_ENERGY, tenergy))
        return false;
    if(!readlabelledint(file, "TIME", 1, MAX_TIME, ttime))
        return false;
    if(!readlabelledint(file, "SCORE", 0, MAX_SCORE, tscore))
        return false;
    if(!readlabelledint(file, "EMERGENCY_TRIPS", 0, EMERGENCY_TRIPS_GRANTED, ttrips))
        return false;

    if(!readlabelledint(file, "INVENTORY", 0, MAX_INVENTORY_CAPACITY, tcount))
        return false;

    if(!readsymbols(file, tinventory, tcount))
        return false;

    if(!expectword(file, "OBJECTIVES"))
        return false;

    for(int i=0; i < NUM_OBJECTIVES; i++)
    {
        int flag=0;
        file >> flag;
        if(file.fail() || (flag != 0 && flag != 1))
            return false;
        tobjectives[i] = (flag == 1);
    }
    if(tobjectives[OBJ_MISSION_WON] || tobjectives[OBJ_MISSION_FAILED])
        return false;

    for(int f=0; f < NUM_FLOORS; f++)
    {
        for(int r=0; r < ROOMS_PER_FLOOR; r++)
        {
            int filefloor = 0, fileroom = 0;
            if(!expectword(file, "ROOM"))
                return false;
            file >> filefloor >> fileroom >> tcounts[f][r];
            if(file.fail() || filefloor != f + 1 || fileroom != r + 1)
                return false;
            if(tcounts[f][r] < 0 || tcounts[f][r] > MAX_ENTITIES_PER_ROOM)
                return false;
            
            for(int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                tentities[f][r][e] = ENT_NONE;

            if(!readsymbols(file, tentities[f][r], tcounts[f][r]))
                return false;
        }
    }
    if(!expectword(file, "END"))
        return false;

    playerfloor = tfloor;
    playerroom = troom;
    energy = tenergy;
    time = ttime;
    score = tscore;
    emergencytripsleft = ttrips;
    inventorycount = tcount;
    for(int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
        inventory[i] = tinventory[i];
    for(int i = 0; i < NUM_OBJECTIVES; i++)
        objectives[i] = tobjectives[i];
    for(int f = 0; f < NUM_FLOORS; f++)
    {
        for(int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entitycounts[f][r] = tcounts[f][r];
            for(int e=0; e < MAX_ENTITIES_PER_ROOM; e++)
                roomentities[f][r][e] = tentities[f][r][e];
        }
    }
    return true;
}

// if an objective is completed it switches the empty brackets with a filled one
static int writechecklistline(ofstream& file, bool done, const char* text, int points)
{
    if(done) 
        file << "[X] ";
    else
        file << "[ ] ";
    file << text << " (+" << points << ")\n";
    if(done)
        return points;

    return 0;
}

// writes a summary report of the current game
void writegamesummaryreport(const char* filename, int score, int remainingenergy, int remainingtime, const bool objectives[NUM_OBJECTIVES], bool victory)
{
    if(filename == nullptr) 
        return;
    ofstream file(filename);
    if(!file.is_open())
    {
        cerr << "ERROR: could not write " << filename << " (does the 'out' folder exist?)\n";
        return;
    }

    file << "THE LAST TRAIN - GAME SUMMARY \n";
    file << "=============================\n";
    if(victory)
        file << "RESULT: VICTORY \n";
    else
        file << "RESULT: DEFEAT\n";

    if(victory)
        file << "REASON: passenger and cat rescued, train prepared and boarded\n";
    else if(remainingenergy <= 0 && remainingtime <= 0) 
        file << "REASON: Energy and Time ran out \n";
    else if(remainingenergy <= 0)
        file << "REASON: Energy ran out\n";
    else if(remainingtime <= 0)
        file << "REASON: Time ran out\n";
    else   
        file << "REASON: Mission not completed\n";

    file << "FINAL_SCORE: " << score << " / " << MAX_SCORE << "\n";
    file << "REMAINING_ENERGY: " << remainingenergy << " / " << MAX_ENERGY << "\n";
    file << "REMAINING_TIME: " << remainingtime << " / " << MAX_TIME << "\n";

    file << "\n OBJECTIVE CHECKLIST\n";
    file << "-------------------\n";
    int total = 0;
    total += writechecklistline(file, objectives[OBJ_MASTER_KEY], "Master Key Collected", SCORE_KEY_COLLECT);
    total += writechecklistline(file, objectives[OBJ_CLUE_4], "Clue digit 4 found", SCORE_CLUE_FOUND);
    total += writechecklistline(file, objectives[OBJ_CLUE_2], "Clue digit 2 found", SCORE_CLUE_FOUND);
    total += writechecklistline(file, objectives[OBJ_CLUE_7], "Clue digit 7 found", SCORE_CLUE_FOUND);
    total += writechecklistline(file, objectives[OBJ_CABINET_UNLOCKED], "Cabinet unlocked (code 427)", SCORE_CABINET_UNLOCK);
    total += writechecklistline(file, objectives[OBJ_TRAIN_KEY], "Train Key acquired", SCORE_TRAIN_KEY);
    total += writechecklistline(file, objectives[OBJ_PASSENGER_RESCUED], "Passenger rescued (F4-R1)", SCORE_RESCUE_PASSENGER);
    total += writechecklistline(file, objectives[OBJ_CAT_SECURED], "Cat secured (F3-R3)", SCORE_SECURE_CAT);
    total += writechecklistline(file, objectives[OBJ_FUSE_INSTALLED], "Fuse installed at panel (F3-R4)", SCORE_INSTALL_FUSE);
    total += writechecklistline(file, objectives[OBJ_LIFT_PASS], "Lift Pass collected (F3-R4)", SCORE_LIFT_PASS);
    total += writechecklistline(file, objectives[OBJ_TRAIN_PREPARED], "Train prepared and boarded (F5-R2)", SCORE_PREPARE_TRAIN);
    total += writechecklistline(file, objectives[OBJ_MISSION_WON], "Full Mission Victory Bonus", SCORE_MISSION_VICTORY);
    file << "CHECKLIST_TOTAL: " << total << "\n";

    file << "\nSESSION AUDIT\n";
    file << "-------------\n";
    file << "COMMANDS: " << auditcount << " (accepted " << auditaccepted << ", rejected " << auditrejected << ")\n";
    file << "Format: #turn command | result | Energy Time Score after the command \n";
    for(int i = 0; i < auditcount; i++)
        file << auditlines[i] << "\n";
    file << "END OF SUMMARY \n";
}