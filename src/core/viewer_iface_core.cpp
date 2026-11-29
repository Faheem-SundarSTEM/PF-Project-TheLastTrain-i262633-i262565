#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
using namespace std;

// Terminal UI and dashboard rendering using primitive parameters

static void printBar(int value, int maxValue) {
    const int WIDTH = 20;
    int filled = (value * WIDTH) / maxValue;
    cout << "[";
    for (int i = 0; i < WIDTH; i++) 
        cout << (i < filled ? '#' : '.');
    cout << "] " << value << "/" << maxValue;
}

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int emergencyTripsLeft) {
    cout << "\n+---------------------------------------------------+\n";
    cout << "| Energy   : "; printBar(energy, MAX_ENERGY); std::cout << "\n";
    cout << "| Location : F" << playerFloor << "-R" << playerRoom << " (" << getRoomName(playerFloor, playerRoom) << ")\n";
    cout << "| Time     : "; printBar(time, MAX_TIME); std::cout << "\n";
    cout << "| Score    : " << score << " / " << MAX_POSSIBLE_SCORE << "\n";
    cout << "| Inventory: ";
    if(inventoryCount == 0) 
        cout << "(empty)";
    for(int i = 0; i < inventoryCount; i++){
        cout << getEntityName(inventory[i]) << " [" << inventory[i] << "]";
        if(i < inventoryCount-1) 
            cout << ", ";
    }
    cout << "\n";
    if(emergencyTripsLeft > 0) 
        cout << "| Emergency Lift 2 trips left: " << emergencyTripsLeft << "\n";
    cout << "+---------------------------------------------------+\n";
}

void renderRoomDetails(int floor, int room,const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount){
    cout << "Room F" << floor << "-R" << room << " - " << getRoomName(floor, room) << "\n";
    int shown = 0;
    for(int e = 0; e < entityCount; e++){
        char s = roomEntities[floor - 1][room - 1][e];
        if (isClueSymbol(s)) continue; // clue digits are only shown by inspecting
        cout << "  you see: [" << s << "] " << getEntityName(s)  << e <<" " << entityCount << "\n";
        shown++;
    }
    if (shown == 0) cout << "  nothing of interest in plain sight (try 'inspect')\n";
}

void renderAsciiBuilding(int playerFloor, int playerRoom,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    cout << "\n  BUILDING MAP  ([R] = you)   D door  W window  L locked  # wall  1 lift1\n";
    for(int f = NUM_FLOORS; f >= 1; f--){
        cout << "  F" << f << " ";
        for(int r = 1; r <= ROOMS_PER_FLOOR; r++){
            if(f == playerFloor && r == playerRoom) 
                cout << "[R" << r << "]";
            else cout << " R" << r << " ";
            if(r < ROOMS_PER_FLOOR){
                char c = horizontalConn[f - 1][r - 1];
                cout << "-" << (c == CONN_NONE ? '?' : c) << "-";
            }
        }
        if (f == 2 || f == 4 || f == 5) cout << "  (Lift 2 at R4)";
        cout << "\n";
    }
    cout << "  Stairs: F1-R1<>F2-R1<>F3-R1 and F4-R1<>F5-R1 | Lift 1: F1<>F2 (R2/R3)\n";
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]){
    cout << "\nObjectives:\n";
    cout << "  [" << (objectives[OBJ_MASTER_KEY] ? 'X' : ' ') << "] Master Key\n";
    cout << "  [" << (objectives[OBJ_CLUE_4] ? 'X' : ' ') << "] Clue 4   ["
              << (objectives[OBJ_CLUE_2] ? 'X' : ' ') << "] Clue 2   ["
              << (objectives[OBJ_CLUE_7] ? 'X' : ' ') << "] Clue 7\n";
    cout << "  [" << (objectives[OBJ_CABINET_UNLOCKED] ? 'X' : ' ') << "] Cabinet unlocked\n";
    cout << "  [" << (objectives[OBJ_TRAIN_KEY] ? 'X' : ' ') << "] Train Key\n";
    cout << "  [" << (objectives[OBJ_FUSE_INSTALLED] ? 'X' : ' ') << "] Fuse installed\n";
    cout << "  [" << (objectives[OBJ_LIFT_PASS] ? 'X' : ' ') << "] Lift Pass\n";
    cout << "  [" << (objectives[OBJ_PASSENGER_RESCUED] ? 'X' : ' ') << "] Passenger rescued\n";
    cout << "  [" << (objectives[OBJ_CAT_SECURED] ? 'X' : ' ') << "] Cat secured\n";
    cout << "  [" << (objectives[OBJ_TRAIN_PREPARED] ? 'X' : ' ') << "] Train prepared & boarded\n";
}

void renderHelp() {
    cout << "\nCommands:\n"
              << "  move F2-R1        move to a connected room (also: move 2 1)\n"
              << "  inspect           search the room for hidden clues\n"
              << "  collect <item>    pick up (symbol or name: key, pack, toolkit, fuse, pass,\n"
              << "                    kit, card, carrier, token)\n"
              << "  use <item>        fuse (at F3-R4), kit (F4-R1), carrier (F3-R3), trainkey (F5-R2)\n"
              << "  unlock <code>     enter the cabinet code (at F5-R1)\n"
              << "  look | map | inv | objectives | status     (free actions)\n"
              << "  save | load       write / restore out/savegame.txt\n"
              << "  help | quit\n";
}
