#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
#include <cstdio>
#include <cstring>
#include <cctype>
using namespace std;
// Modular simulation loop using primitive variables

// ---------------------------------------------------------------- handlers

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational){
    char type = CONN_NONE;
    if(!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, type)){
        cout << "  Rejected: F" << targetFloor <<"-R"<<targetRoom<<" is not directly connected to your room.\n";
        return false;
    }
    if(!canTraverse(targetFloor, targetRoom, type, inventory, inventoryCount,emergencyTripsLeft, lift2Operational)){
        if(type == CONN_LOCKED_DOOR) cout << "  Rejected: the door is locked - you need the Master Key.\n";
        else if(type == CONN_LIFT2) cout << "  Rejected: Lift 2 is dead (install the Fuse and hold the Lift Pass, or use the Emergency Card).\n";
        else cout << "  Rejected: you cannot go that way.\n";
        return false;
    }

    int dE = COST_MOVE_ORDINARY_ENERGY, dT = COST_MOVE_ORDINARY_TIME;
    if (type == CONN_WINDOW) { 
        dE = COST_MOVE_WINDOW_ENERGY; 
        dT = COST_MOVE_WINDOW_TIME; 
    }else if (type == CONN_LIFT1 || type == CONN_LIFT2){ 
        dE = COST_MOVE_LIFT_ENERGY; 
        dT = COST_MOVE_LIFT_TIME; 
    }
    if (type == CONN_LIFT2 && !lift2Operational){
        emergencyTripsLeft--;
        cout << "  (Emergency trip used - " << emergencyTripsLeft << " left)\n";
    }
    applyResourceDelta(energy, time, dE, dT);
    currentFloor = targetFloor;
    currentRoom = targetRoom;
    cout << "  You move to F" << targetFloor << "-R" << targetRoom << " (" << getRoomName(targetFloor, targetRoom) << ").\n";
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score){
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    bool foundAny = false;
    for(int e = 0; e < entityCount; e++){
        char s = roomEntities[currentFloor - 1][currentRoom - 1][e];
        int idx = -1;
        if(s == ENT_CLUE_4) idx = OBJ_CLUE_4;
        else if (s == ENT_CLUE_2) idx = OBJ_CLUE_2;
        else if (s == ENT_CLUE_7) idx = OBJ_CLUE_7;
        if (idx < 0) continue;
        foundAny = true;
        if(!objectives[idx]){
            objectives[idx] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "  You discover a cabinet clue digit: " << s << "  (+" << SCORE_CLUE_FOUND << ")\n";
        } else {
            cout << "  The clue digit " << s << " is still scratched here (already recorded).\n";
        }
    }
    if (!foundAny) cout << "  You search carefully but find nothing hidden.\n";
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft){
    int f = currentFloor - 1, r = currentRoom - 1;
    int index = -1;
    for(int e = 0; e < entityCount; e++){
        if(roomEntities[f][r][e] == itemSymbol) { index = e; break; }
    }
    if (index < 0) {
        cout << "  Rejected: there is no such item here.\n";
        return false;
    }
    bool collectible = (itemSymbol == ENT_MASTER_KEY || itemSymbol == ENT_ENERGY_PACK || itemSymbol == ENT_EMERGENCY_TOOLKIT || itemSymbol == ENT_FUSE ||
                        itemSymbol == ENT_LIFT_PASS || itemSymbol == ENT_MEDICAL_KIT || itemSymbol == ENT_EMERGENCY_CARD || itemSymbol == ENT_CAT_CARRIER ||
                        itemSymbol == ENT_OBSERVATION_TOKEN);
    if(!collectible){
        cout << "  Rejected: " << getEntityName(itemSymbol) << " cannot be picked up.\n";
        return false;
    }
    bool goesToInventory = (itemSymbol != ENT_ENERGY_PACK && itemSymbol != ENT_EMERGENCY_TOOLKIT &&
                            itemSymbol != ENT_OBSERVATION_TOKEN);
    if (goesToInventory && inventoryCount >= MAX_INVENTORY_CAPACITY) {
        cout << "  Rejected: your inventory is full.\n";
        return false;
    }

    // Valid: charge first, then apply the pickup effect
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
    for(int e = index; e < entityCount - 1; e++) roomEntities[f][r][e] = roomEntities[f][r][e + 1];
    roomEntities[f][r][entityCount - 1] = ENT_NONE;
    entityCount--;

    if (goesToInventory) addItem(inventory, inventoryCount, itemSymbol);
    cout << "  Collected: " << getEntityName(itemSymbol) << ".\n";

    switch (itemSymbol){
        case ENT_MASTER_KEY:
            objectives[OBJ_MASTER_KEY] = true;
            applyScoreDelta(score, SCORE_KEY_COLLECT);
            break;
        case ENT_ENERGY_PACK:
            applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
            cout << "  Energy restored (+" << BONUS_ENERGY_PACK << ", capped).\n";
            break;
        case ENT_EMERGENCY_TOOLKIT:
            applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
            cout << "  Energy restored (+" << BONUS_EMERGENCY_TOOLKIT << ", capped).\n";
            break;
        case ENT_OBSERVATION_TOKEN:
            applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
            cout << "  Time extended (+" << BONUS_OBSERVATION_TOKEN << ", capped).\n";
            break;
        case ENT_FUSE:
            objectives[OBJ_FUSE_COLLECTED] = true;
            break;
        case ENT_LIFT_PASS:
            objectives[OBJ_LIFT_PASS] = true;
            applyScoreDelta(score, SCORE_LIFT_PASS);
            break;
        case ENT_EMERGENCY_CARD:
            emergencyTripsLeft = EMERGENCY_TRIPS_GRANTED;
            cout << "  The card grants " << EMERGENCY_TRIPS_GRANTED << " emergency trips on Lift 2.\n";
            break;
        case ENT_CAT_CARRIER:
            objectives[OBJ_CAT_CARRIER] = true;
            break;
        default:
            break;
    }
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]){
    if(!hasItem(inventory, inventoryCount, itemSymbol)){
        cout << "  Rejected: you are not carrying that item.\n";
        return false;
    }

    if (itemSymbol == ENT_FUSE) {
        if (currentFloor != 3 || currentRoom != 4) {
            cout << "  Rejected: the Fuse belongs in the Control Panel at F3-R4.\n";
            return false;
        }
        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
            cout << "  Rejected: the Fuse cannot be installed.\n";
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        cout << "  Fuse installed (+" << SCORE_INSTALL_FUSE << ").\n";
        if (isLift2Operational(objectives)) cout << "  Lift 2 hums to life!\n";
        else cout << "  Lift 2 still needs the Lift Pass.\n";
        return true;
    }
    if (itemSymbol == ENT_MEDICAL_KIT) {
        if (currentFloor != 4 || currentRoom != 1 || objectives[OBJ_PASSENGER_RESCUED]) {
            cout << "  Rejected: nobody here needs the Medical Kit.\n";
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        cout << "  You treat the injured passenger. Passenger rescued! (+" << SCORE_RESCUE_PASSENGER << ")\n";
        return true;
    }
    if (itemSymbol == ENT_CAT_CARRIER) {
        if (currentFloor != 3 || currentRoom != 3 || objectives[OBJ_CAT_SECURED]) {
            cout << "  Rejected: there is no cat to secure here.\n";
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        cout << "  The cat hops into the carrier. Cat secured! (+" << SCORE_SECURE_CAT << ")\n";
        return true;
    }
    if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
        if (currentFloor != 5 || currentRoom != 2) {
            cout << "  Rejected: the train can only be prepared at F5-R2.\n";
            return false;
        }
        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED]) {
            cout << "  Rejected: you will not leave without the passenger AND the cat.\n";
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_TRAIN_PREPARED] = true;
        objectives[OBJ_MISSION_WON] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN + SCORE_MISSION_VICTORY);
        cout << "  The train is prepared and everyone boards! (+" << SCORE_PREPARE_TRAIN
             << " +" << SCORE_MISSION_VICTORY << ")\n";
        return true;
    }
    cout << "  Rejected: " << getEntityName(itemSymbol) << " has no use right now"
              << (itemSymbol == ENT_MASTER_KEY ? " (the Master Key works automatically on the F3 door)" : "") << ".\n";
    return false;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                int& energy, int& time, int& score,
                                char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                                bool objectives[NUM_OBJECTIVES]) {
    if(currentFloor != 5 || currentRoom != 1){
        cout << "  Rejected: the security cabinet is in F5-R1.\n";
        return false;
    }
    if(objectives[OBJ_CABINET_UNLOCKED]){
        cout << "  Rejected: the cabinet is already open.\n";
        return false;
    }
    if(!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]){
        cout << "  Rejected: you have not found all three clue digits yet.\n";
        return false;
    }
    if(!verifyCabinetCode(code, objectives)){
        cout << "  Rejected: wrong code.\n";
        return false;
    }
    if(inventoryCount >= MAX_INVENTORY_CAPACITY){
        cout << "  Rejected: your inventory is full.\n";
        return false;
    }
    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    addItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY);
    objectives[OBJ_TRAIN_KEY] = true;
    applyScoreDelta(score, SCORE_TRAIN_KEY);
    cout << "  Click! The cabinet opens and you take the Train Key. (+"
              << SCORE_CABINET_UNLOCK << " +" << SCORE_TRAIN_KEY << ")\n";
    return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]){
    return objectives[OBJ_MISSION_WON] || energy <= 0 || time <= 0;
}

// ---------------------------------------------------------------- loop helpers

static char parseItemToken(const char* tok){
    if (tok == nullptr || tok[0] == '\0') return '\0';
    if (tok[1] == '\0') return tok[0];
    if (stringEqualsIgnoreCase(tok, "key") || stringEqualsIgnoreCase(tok, "masterkey")) return ENT_MASTER_KEY;
    if (stringEqualsIgnoreCase(tok, "pack") || stringEqualsIgnoreCase(tok, "energy")) return ENT_ENERGY_PACK;
    if (stringEqualsIgnoreCase(tok, "toolkit")) return ENT_EMERGENCY_TOOLKIT;
    if (stringEqualsIgnoreCase(tok, "fuse")) return ENT_FUSE;
    if (stringEqualsIgnoreCase(tok, "pass") || stringEqualsIgnoreCase(tok, "liftpass")) return ENT_LIFT_PASS;
    if (stringEqualsIgnoreCase(tok, "kit") || stringEqualsIgnoreCase(tok, "medkit")) return ENT_MEDICAL_KIT;
    if (stringEqualsIgnoreCase(tok, "card")) return ENT_EMERGENCY_CARD;
    if (stringEqualsIgnoreCase(tok, "carrier")) return ENT_CAT_CARRIER;
    if (stringEqualsIgnoreCase(tok, "token")) return ENT_OBSERVATION_TOKEN;
    if (stringEqualsIgnoreCase(tok, "trainkey") || stringEqualsIgnoreCase(tok, "train")) return ENT_CABINET_TRAIN_KEY;
    return '\0';
}

// Reads one line. Returns false on end of input. Over-long lines are truncated safely.
static bool readLine(char* buffer){
    cin.getline(buffer, MAX_LINE_LEN);
    if (cin.eof() && cin.gcount() == 0) return false;
    trimWhitespace(buffer);
    return true;
}

static void finishGame(int score, int energy, int time, bool objectives[NUM_OBJECTIVES],
                       int validActions, int rejectedActions) {
    bool victory = objectives[OBJ_MISSION_WON];
    if (!victory) objectives[OBJ_MISSION_FAILED] = true;
    printHeader(victory ? "MISSION COMPLETE - VICTORY" : "MISSION FAILED - DEFEAT");
    cout << "Final score: " << score << " / " << MAX_POSSIBLE_SCORE
              << " | Energy " << energy << " | Time " << time << "\n";
    writeGameSummaryReport(SUMMARY_FILE_PATH, score, energy, time, objectives, victory,
                           validActions, rejectedActions);
    cout << "Summary written to " << SUMMARY_FILE_PATH << "\n";
}
// Main game loop

void runSimulation(int& playerFloor, int& playerRoom,
int& energy, int& time, int& score,
char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {

    char line[MAX_LINE_LEN];
    char word[MAX_LINE_LEN];
    char arg[MAX_LINE_LEN];
    int validActions = 0, rejectedActions = 0;

    renderHelp();
    renderAsciiBuilding(0, 0, horizontalConn);

    // Starting room selection
    while (playerFloor == 0) {
        cout << "\nChoose your starting room (e.g. F1-R2), or 'load': " << flush;

        if (!readLine(line)) return;

        cout << line << "\n";

        if (stringEqualsIgnoreCase(line, "load")) {
            if (loadGameStateFromFile(SAVE_FILE_PATH, playerFloor, playerRoom, energy, time, score,
                inventory, inventoryCount, objectives, emergencyTripsLeft,
                roomEntities, entityCounts)) {
                cout << " Game restored from " << SAVE_FILE_PATH << ".\n";
            }
            else {
                cout << " Could not load a valid save file.\n";
            }
            continue;
        }

        int f = 0, r = 0;

        if (!parseRoomToken(line, f, r)) {
            cout << " Invalid room. Use the form F<1-5>-R<1-4>.\n";
            continue;
        }

        if(!validateStartingRoom(f, r, horizontalConn)){
            cout << " That room cannot be used as a start.\n";
            continue;
        }

        playerFloor = f;
        playerRoom = r;

        cout << " Starting in F" << f << "-R" << r << ". All 20 rooms are reachable from here.\n";
    }

    // Main command loop
    while (true) {
        objectives[OBJ_LIFT2_ACTIVE] = isLift2Operational(objectives);

        renderDashboard(playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft);

        renderRoomDetails(playerFloor, playerRoom, roomEntities,
                          entityCounts[playerFloor - 1][playerRoom - 1]);

        cout << "> " << flush;

        if (!readLine(line)) {
            saveGameStateToFile(SAVE_FILE_PATH, playerFloor, playerRoom, energy, time, score,
                                inventory, inventoryCount, objectives, emergencyTripsLeft,
                                roomEntities, entityCounts);

            cout << "\n(end of input - progress saved to " << SAVE_FILE_PATH << ")\n";
            return;
        }

        cout << line << "\n";

        word[0] = '\0';
        arg[0] = '\0';

        if (std::sscanf(line, "%255s %255[^\n]", word, arg) < 1) continue;

        trimWhitespace(arg);

        bool charged = false;
        bool gameAction = false;

        int fl = playerFloor, rm = playerRoom;
        int& cnt = entityCounts[fl - 1][rm - 1];

        if (stringEqualsIgnoreCase(word, "move") ||
            stringEqualsIgnoreCase(word, "go")) {

            gameAction = true;

            int tf = 0, tr = 0;

            if (!parseRoomToken(arg, tf, tr)) {
                cout << " Rejected: usage 'move F2-R1'.\n";
            }
            else {
                charged = handleMoveCommand(tf, tr, playerFloor, playerRoom, energy, time,
                    horizontalConn, inventory, inventoryCount, emergencyTripsLeft,
                    isLift2Operational(objectives));
            }
        }
        else if (stringEqualsIgnoreCase(word, "inspect")) {
            gameAction = true;
            charged = handleInspectCommand(fl, rm, energy, time, roomEntities,
                                            cnt, objectives, score);
        }
        else if (stringEqualsIgnoreCase(word, "collect") ||
                 stringEqualsIgnoreCase(word, "take")) {

            gameAction = true;

            char item = parseItemToken(arg);

            if (item == '\0') {
                cout << " Rejected: unknown item '" << arg << "'.\n";
            }
            else {
                charged = handleCollectCommand(item, fl, rm, energy, time, score,
                    roomEntities, cnt, inventory, inventoryCount,
                    objectives, emergencyTripsLeft);
            }
        }
        else if (stringEqualsIgnoreCase(word, "use")) {
            gameAction = true;

            char item = parseItemToken(arg);

            if (item == '\0') {
                cout << " Rejected: unknown item '" << arg << "'.\n";
            }
            else {
                charged = handleUseCommand(item, fl, rm, energy, time, score,
                                            inventory, inventoryCount, objectives);
            }
        }
        else if (stringEqualsIgnoreCase(word, "unlock")) {
            gameAction = true;

            if (arg[0] == '\0') {
                cout << " Rejected: usage 'unlock <code>'.\n";
            }
            else {
                charged = handleUnlockCabinetCommand(arg, fl, rm, energy, time, score,
                                                      inventory, inventoryCount, objectives);
            }
        }
        else if (stringEqualsIgnoreCase(word, "look")) {
            cout << " (nothing changes)\n";
        }
        else if (stringEqualsIgnoreCase(word, "map")) {
            renderAsciiBuilding(playerFloor, playerRoom, horizontalConn);
        }
        else if (stringEqualsIgnoreCase(word, "inv") ||
                 stringEqualsIgnoreCase(word, "status")) {
            cout << " (see dashboard)\n";
        }
        else if (stringEqualsIgnoreCase(word, "objectives")) {
            renderObjectivesChecklist(objectives);
        }
        else if (stringEqualsIgnoreCase(word, "help")) {
            renderHelp();
        }
        else if (stringEqualsIgnoreCase(word, "save")) {
            if (saveGameStateToFile(SAVE_FILE_PATH, playerFloor, playerRoom, energy, time, score,
                inventory, inventoryCount, objectives, emergencyTripsLeft,
                roomEntities, entityCounts)) {
                cout << " Game saved to " << SAVE_FILE_PATH << ".\n";
            }
            else {
                cout << " Error: could not write the save file.\n";
            }
        }
        else if (stringEqualsIgnoreCase(word, "load")) {
            if (loadGameStateFromFile(SAVE_FILE_PATH, playerFloor, playerRoom, energy, time, score,
                inventory, inventoryCount, objectives, emergencyTripsLeft,
                roomEntities, entityCounts)) {
                cout << " Game restored from " << SAVE_FILE_PATH << ".\n";
            }
            else {
                cout << " Error: save file missing or corrupt - current game unchanged.\n";
            }
        }
        else if (stringEqualsIgnoreCase(word, "quit") ||
                 stringEqualsIgnoreCase(word, "exit")) {

            saveGameStateToFile(SAVE_FILE_PATH, playerFloor, playerRoom, energy, time, score,
                                inventory, inventoryCount, objectives, emergencyTripsLeft,
                                roomEntities, entityCounts);

            cout << " Progress saved to " << SAVE_FILE_PATH << ". Goodbye.\n";
            return;
        }
        else {
            cout << " Unknown command '" << word << "' (type 'help').\n";
        }
        if (gameAction) {
            if (charged) validActions++;
            else rejectedActions++;
        }
        // Check whether the game has ended
        if (checkEndConditions(energy, time, objectives)) {
            finishGame(score, energy, time, objectives, validActions, rejectedActions);
            return;
        }
    }
}
