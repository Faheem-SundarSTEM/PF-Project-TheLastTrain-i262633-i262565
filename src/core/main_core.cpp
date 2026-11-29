#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include <iostream>
using namespace std;
int main() {
    // Player State Primitives
    int playerFloor = 1;
    int playerRoom = 1;
    int energy = INITIAL_ENERGY;
    int time = INITIAL_TIME;
    int score = INITIAL_SCORE;
    
    char inventory[MAX_INVENTORY_CAPACITY];
    int inventoryCount = 0;
    int emergencyTripsLeft = 0;

    // Objective State Booleans
    bool objectives[NUM_OBJECTIVES] = { false };

    // Building Connectivity & Entity Parallel Matrices
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = { 0 };

    const char* mapFile = "data/building.txt";
    const char* initStateFile = "data/initial-state.txt";

    if (!loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts)) {
        cerr << "Error: Could not load " << mapFile << "\n";
        return 1;
    }

    if (!loadInitialState(initStateFile, playerFloor, playerRoom, energy, time, score,
                          inventory, inventoryCount, objectives, emergencyTripsLeft)) {
        cerr << "Error: Could not load " << initStateFile << "\n";
        return 1;
    }

    // std::cout << "Horizontal Connections:\n";
    // for (int f = 0; f < NUM_FLOORS; ++f) {
    //     for (int r = 0; r < ROOMS_PER_FLOOR - 1; ++r) {
    //         std::cout << horizontalConn[f][r] << ' ';
    //     }
    //     std::cout << '\n';
    // }
    // cout << "Room Entities:\n";
    // for (int f = 0; f < NUM_FLOORS; ++f) {
    //     for (int r = 0; r < ROOMS_PER_FLOOR; ++ r) {
    //         std::cout << "Floor " << (f + 1) << ", Room " << (r + 1) << ": ";
    //         for (int e = 0; e < entityCounts[f][r]; ++e) {
    //             std::cout << roomEntities[f][r][e] << ' ';
    //         }
    //         std::cout << '\n';
    //     }
    // }
    // cout << "test entityCounts:\n";
    // for (int f = 0; f < NUM_FLOORS; ++f) {
    //     for (int r = 0; r < ROOMS_PER_FLOOR; ++r) {
    //         std::cout << "Floor " << (f + 1) << ", Room " << (r + 1) << ": " << entityCounts[f][r] << '\n';
    //     }
    // }
    cerr << "===========================================\n";
    cerr << " THE LAST TRAIN - SIMULATION INITIALIZED   \n";
    cerr << "===========================================\n";

    runSimulation(playerFloor, playerRoom, energy, time, score,
                  inventory, inventoryCount, objectives, emergencyTripsLeft,
                  horizontalConn, roomEntities, entityCounts);
    
    

    return 0;
}
