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

static void addtext(char line[MAX_LINE_LEN], int& pos, const char* text)
{
    for(int i = 0; text[i] != '\0' && pos < MAX_LINE_LEN - 1; i++)
    {
        line[pos++] = text[i];
    }
    line[pos] = '\0';
}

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

static void growauditlog()
{
    int newcapacity;
    if(auditcapacity == 0)
        newcapacity = 16;
    else
        newcapacity *= 2;

    char** bigger = new char*[newcapacity];
    for(int i=0; i<auditcount; i++)
    {
        bigger[i] = auditlines[i];
    }
    delete[] auditlines;
    auditlines = bigger;
    auditcapacity = newcapacity;
}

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
    addnumber(line, pos, " ");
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

    audtlines[auditcount] = new char[pos + 1];
    copystring(auditlines[auditcount], line, pos + 1);
    auditcount++;

    if(accepted)
        auditaccepted++;
    else
        auditrejected++;
}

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

