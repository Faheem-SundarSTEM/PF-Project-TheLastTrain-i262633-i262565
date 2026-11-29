#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
using namespace std;
// Modular simulation loop using primitive variables


void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    // char line[MAX_LINE_LEN];
    // char word[MAX_LINE_LEN];
    // char arg[MAX_LINE_LEN];
    // int validActions = 0, rejectedActions = 0;

   

    renderHelp();
    renderAsciiBuilding(playerFloor, playerRoom,horizontalConn);
    renderDashboard(playerFloor, playerRoom, energy, time, score,
                    inventory, inventoryCount, emergencyTripsLeft);
                
    renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]);
    renderObjectivesChecklist(objectives);
    cout << entityCounts[playerFloor - 1][playerRoom - 1] << "\n";

}