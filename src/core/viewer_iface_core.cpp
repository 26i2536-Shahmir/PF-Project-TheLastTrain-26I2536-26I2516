#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include "physics.h"
#include <fstream>
#include <iostream>
using namespace std;

// Terminal UI and dashboard rendering using primitive parameters

const int BAR_WIDTH = 20;

static void printbar(const char* label, int value, int maximum)
{
    int filled = clampint(value, 0, maximum) * BAR_WIDTH / maximum;
    cout << label << " [";
    for(int i=0; i < BAR_WIDTH; i++)
    {
        if(i < filled)
            cout << "#";
        else
            cout << "-";
    }
    cout << "]" << value << "/" << maximum << "\n";
}

void renderdashboard(int playerfloor, int playerroom, int energy, int time, int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventorycount, int emergencytripsleft)
{
    cout << "-------------------------------------------\n";
    cout << " Location: F" << playerfloor << "-R" << playerroom << " (" << getroomname(playerfloor, playerroom) << ")\n";
    printbar(" energy  ", energy, MAX_ENERGY);
    printbar(" Time  ", time, MAX_TIME);
    cout << " Score: " << score << " / " << MAX_SCORE << "\n";
    cout << " Inventory: ";
    if(inventorycount <= 0)
        cout << "(empty)";
    for(int i=0; i < inventorycount && i < MAX_INVENTORY_CAPACITY; i++)
    {
        if(i>0)
            cout << ", ";
        cout << getentityname(inventory[i]) << " [" << inventory[i] << "]";
    }
    cout << "\n";
    if(emergencytripsleft > 0) 
        cout << " Emergency Lift 2 trips left: " << emergencytripsleft << "\n";
    cout << "-------------------------------------------\n";
}

void renderroomdetails(int floor, int room, const char roomentities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entitycount)
{
    if(!isvalidroom(floor, room))
    {
        cout << " (unknown room)\n";
        return;
    }
    int shown=0;
    cout << " In this room:";
    for(int i=0; i < entitycount && i < MAX_ENTITIES_PER_ROOM; i++)
    {
        char symbol = roomentities[floor - 1][room - 1][i];
        if(symbol == ENT_CLUE_4 || symbol == ENT_CLUE_2 || symbol == ENT_CLUE_7)
            continue;
        if(shown == 0)
            cout << " ";
        else    cout << ", ";
        cout << getentityname(symbol) << " [" << symbol << "]";
        shown++;
    }
    if(shown == 0) 
        cout << " nothing visible";
    cout << "\n";
}

void renderasciibuilding(int playerfloor, int playerroom)
{
    ifstream file("data/building.txt");
    if(!file.is_open())
    {
        cout << "(map file data/building.txt is not available)\n";
        return; 
    }

    char label[6] = { 'F', char('0' + playerfloor), '-', 'R', char('0' + playerroom), '\0'};
    const int LABEL_LEN = 5;

    char line[MAX_LINE_LEN];
    while(file.getline(line, MAX_LINE_LEN))
    {
        // removing '\r' and spaces from the end only
        int length = stringlength(line);
        while(length > 0 && (line[length - 1] == '\r' || line[length - 1] == ' '))
            line[--length] = '\0';
        if(length == 0) 
            break;

        // [P]
        for(int col = 0; col + LABEL_LEN + 3 < length; col++)
        {
            int k = 0;
            while(k < LABEL_LEN && line[col + k] == label[k])
                k++;
            int mark = col + LABEL_LEN + 1;
            if(k == LABEL_LEN && line[mark] == ' ' && line[mark + 1] == ' ' && line[mark + 2] == ' ')
            {
                line[mark] = '[';
                line[mark + 1] = 'P';
                line[mark + 2] = ']';
                break;
            }
        }
        cout << line << "\n";
    }
    cout << "[P] = you  D = door  W = window  L = locked door  # = wall \n S1-S3 = stairs (room 1)  L1 = Lift 1  L2 = Lift 2 (room 4)\n Item symbols show the starting positions. \n";
}

static void printobjective(bool done, const char* text)
{
    if(done)
        cout << " [X] " << text << "\n";
    else
        cout << " [ ] " << text << "\n";
}

void renderobjectiveschecklist(const bool objectives[NUM_OBJECTIVES])
{
    cout << "Objectives: \n";
    printobjective(objectives[OBJ_MASTER_KEY], "Collect the Master Key(+10)");
    printobjective(objectives[OBJ_CLUE_4], "Find clue digit in F3-R2(+10)");
    printobjective(objectives[OBJ_CLUE_2], "Find clue digit in F4-R3(+10)");
    printobjective(objectives[OBJ_CLUE_7], "Find clue digit in F5-R1(+10)");
    printobjective(objectives[OBJ_CABINET_UNLOCKED], "Unlock the cabinet in F5-R1(+30)");
    printobjective(objectives[OBJ_TRAIN_KEY], "Take the Train Key(+10)");
    printobjective(objectives[OBJ_FUSE_INSTALLED], "Install the Fuse at the Control Panel, F3-R4(+20)");
    printobjective(objectives[OBJ_LIFT_PASS], "Collect the Lift Pass(+20)");
    printobjective(objectives[OBJ_LIFT2_ACTIVE], "Lift 2 in normal operation(Fuse + Lift Pass)(+20)");
    printobjective(objectives[OBJ_PASSENGER_RESCUED], "Rescuse the passenger in F4-R1(+100)");
    printobjective(objectives[OBJ_CAT_SECURED], "Secure the cat in F3-R3(+100)");
    printobjective(objectives[OBJ_TRAIN_PREPARED], "Prepare the train at F5-R2(+100)");
    printobjective(objectives[OBJ_MISSION_WON], "Full Mission Victory(+100)");

}