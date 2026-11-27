#include "switches.h"
#include "physics.h"
#include "util.h"
#include <cstring>

bool canUseLift1(int fromFloor, int toFloor){
    return (fromFloor == 1 && toFloor == 2) || (fromFloor == 2 && toFloor == 1);
}

static bool isLift2Floor(int f){ 
    return f == 2 || f == 4 || f == 5; 
}
bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft){
    if (!isLift2Floor(fromFloor) || !isLift2Floor(toFloor) || fromFloor == toFloor)
        return false;
    return lift2Operational || emergencyTripsLeft > 0;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount){
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score){
    if (objectives[OBJ_FUSE_INSTALLED]) return false;
    if (!hasItem(inventory, inventoryCount, ENT_FUSE)) return false;
    removeItem(inventory, inventoryCount, ENT_FUSE);
    objectives[OBJ_FUSE_INSTALLED] = true;
    applyScoreDelta(score, SCORE_INSTALL_FUSE);
    return true;
}

bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]){
    if (enteredCode == nullptr) return false;
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) return false;
    return stringEquals(enteredCode, "427");
}

bool isLift2Operational(const bool objectives[NUM_OBJECTIVES]){
    return objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];
}
