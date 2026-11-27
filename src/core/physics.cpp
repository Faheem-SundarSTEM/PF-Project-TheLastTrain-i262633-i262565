#include "physics.h"
#include "util.h"
#include "config.h"
#include <algorithm>
#include <cstdlib>
using namespace std;

// Movement validation and resource adjustments without structures

static bool isLift2Room(int f, int r) {
    return r == 4 && (f == 2 || f == 4 || f == 5);
}
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType){
    outConnType = CONN_NONE;
    if(fromF < 1 || fromF > NUM_FLOORS || toF < 1 || toF > NUM_FLOORS)
        return false;
    if(fromR < 1 || fromR > ROOMS_PER_FLOOR || toR < 1 || toR > ROOMS_PER_FLOOR) 
        return false;
    if(fromF == toF && fromR == toR) 
        return false;

    // Same floor,
    if(fromF == toF){
        if(abs(fromR - toR) == 1){
            int left = min(fromR, toR);
            char c = horizontalConn[fromF - 1][left - 1];
            if(c == CONN_DOOR || c == CONN_WINDOW || c == CONN_LOCKED_DOOR){//check for master key.
                outConnType = c;
                return true;
            }
        }
        return false;
    }

    // Staircases S1 F1-R1<->F2-R1, S2 F2-R1<->F3-R1, S3 F4-R1<->F5-R1
    if(fromR == 1 && toR == 1){
        int lo = min(fromF, toF);
        int hi = max(fromF, toF);
        if((lo == 1 && hi == 2) || (lo == 2 && hi == 3) || (lo == 4 && hi == 5)){
            outConnType = CONN_STAIR;
            return true;
        }
    }

    // Lift 1 floors 1 and 2, rooms R2/R3 on both
    if(((fromF == 1 && toF == 2) || (fromF == 2 && toF == 1)) &&
        (fromR == 2 || fromR == 3) && (toR == 2 || toR == 3)){
        outConnType = CONN_LIFT1;
        return true;
    }

    // Lift 2 F2-R4, F4-R4, F5-R4 (bypasses floor 3)
    if(isLift2Room(fromF, fromR) && isLift2Room(toF, toR)){
        outConnType = CONN_LIFT2;
        return true;
    }
    return false;
}

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational){
    if(targetFloor < 1 || targetFloor > NUM_FLOORS) return false;
    if(targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR) return false;
    switch(connType){
        case CONN_DOOR:
        case CONN_WINDOW:
        case CONN_STAIR:
        case CONN_LIFT1:
            return true;
        case CONN_LOCKED_DOOR:
            return unlockFloor3Door(inventory, inventoryCount);//defined in switches.cpp
        case CONN_LIFT2:
            return lift2Operational || emergencyTripsLeft > 0;
        default:
            return false; // wall or no connection
    }
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol){
    for(int i = 0; i < inventoryCount; i++){
        if(inventory[i] == itemSymbol){
            return true;
        }
    }
    return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol){
    if(inventoryCount >= MAX_INVENTORY_CAPACITY){
        return false; // Inventory full
    }
    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol){
    for(int i = 0; i < inventoryCount; i++){
        if(inventory[i] == itemSymbol){
            for(int j = i; j < inventoryCount - 1; j++){ // shifting items left
                inventory[j] = inventory[j + 1];
            }
            inventoryCount--;
            return true;
        }
    }
    return false; // Item not found
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime){
    
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time + deltaTime, 0, MAX_TIME);
}
void applyScoreDelta(int& score, int deltaScore){
    score += deltaScore;
    // score = clampInt(score, 0, MAX_SCORE);
}
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType){

}                  
