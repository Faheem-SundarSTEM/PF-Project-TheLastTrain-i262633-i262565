#include "level.h"
#include "physics.h"
#include "util.h"
#include <fstream>
#include <cstring>
#include <cctype>
#include <cstdio>
#include <cstdlib>

using namespace std;

// Modular implementation using primitive arrays for map parsing and verification

static const char* ROOM_NAMES[NUM_FLOORS][ROOMS_PER_FLOOR] = {
    { "Entrance Lobby", "Reception", "Waiting Area", "Utility Room" },
    { "Lounge", "Archive", "Lab", "Meeting Room" },
    { "Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room" },
    { "First Aid Station", "Medical Room", "Maintenance Corridor", "Office" },
    { "Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck" }
};

const char* getEntityName(char s){
    switch(s){
        case ENT_MASTER_KEY:
            return "Master Key";
        case ENT_ENERGY_PACK:
            return "Energy Pack";
        case ENT_EMERGENCY_TOOLKIT: 
            return "Emergency Toolkit";
        case ENT_CLUE_4:            
            return "Clue Digit 4";
        case ENT_FUSE:              
            return "Fuse";
        case ENT_CAT:               
            return "Stranded Cat";
        case ENT_CONTROL_PANEL:     
            return "Control Panel";
        case ENT_LIFT_PASS:         
            return "Lift Pass";
        case ENT_PASSENGER:         
            return "Injured Passenger";
        case ENT_MEDICAL_KIT:       
            return "Medical Kit";
        case ENT_EMERGENCY_CARD:    
            return "Emergency Access Card";
        case ENT_CLUE_2:            
            return "Clue Digit 2";
        case ENT_CLUE_7:            
            return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY: 
            return "Cabinet / Train Key";
        case ENT_CAT_CARRIER:       
            return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN: 
            return "Observation Token";
        default:                    
            return "Unknown Item";
    }
}
static bool parseYesNo(const char* v, bool& out){
    if(stringEqualsIgnoreCase(v, "YES")){
        out = true; 
        return true; 
    }
    if(stringEqualsIgnoreCase(v, "NO")){ 
        out = false; 
        return true; 
    }
    return false;
}

static bool isInventorySymbol(char c) {
    return c == ENT_MASTER_KEY || c == ENT_FUSE || c == ENT_LIFT_PASS || c == ENT_MEDICAL_KIT ||
           c == ENT_EMERGENCY_CARD || c == ENT_CAT_CARRIER || c == ENT_CABINET_TRAIN_KEY;
}

bool loadInitialState(const char* filename,int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft){
    playerFloor = 0;
    playerRoom = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;
    for(int i = 0; i < MAX_INVENTORY_CAPACITY; i++) inventory[i] = ENT_NONE;
    for(int i = 0; i < NUM_OBJECTIVES; i++) objectives[i] = false;

    if(filename == nullptr) return false;
    ifstream file(filename);
    if(!file.is_open()) return false;

    char line[MAX_LINE_LEN];
    while(file.good()){
        file.getline(line, MAX_LINE_LEN);
        trimWhitespace(line);
        char* colon = strchr(line, ':');
        if(colon == nullptr) continue;//skip lines with no colon
        *colon = '\0';
        char* key = line;
        char* val = colon + 1;
        trimWhitespace(key);
        trimWhitespace(val);

        bool flag = false;
        if(stringEquals(key, "START_ROOM")){
            if (!stringEquals(val, "PLAYER_SELECTS")){
                int f = 0, r = 0;
                // if (!parseRoomToken(val, f, r)) return false;
                playerFloor = f;
                playerRoom = r;
            }
        }else if (stringEquals(key, "INITIAL_ENERGY")){
            energy = atoi(val);
            if (energy < 1 || energy > MAX_ENERGY) return false;
        }else if (stringEquals(key, "INITIAL_TIME")){
            time = atoi(val);
            if (time < 1 || time > MAX_TIME) return false;
        }else if (stringEquals(key, "INITIAL_SCORE")){
            score = atoi(val);
            if (score < 0) return false;
        }else if (stringEquals(key, "INITIAL_INVENTORY")){
            if(!stringEquals(val, "NONE")) {
                for(int i = 0; val[i] != '\0'; i++){
                    if(val[i] == ' ' || val[i] == ',') continue;
                    if(!isInventorySymbol(val[i]) || !addItem(inventory, inventoryCount, val[i])) return false;
                }
            }
        }else if (stringEquals(key, "PASSENGER_RESCUED")){
            if (!parseYesNo(val, flag)) return false;
            objectives[OBJ_PASSENGER_RESCUED] = flag;
        }else if (stringEquals(key, "CAT_RESCUED")){
            if (!parseYesNo(val, flag)) return false;
            objectives[OBJ_CAT_SECURED] = flag;
        }else if (stringEquals(key, "CLUES_COLLECTED")){
            if(!stringEquals(val, "NONE")){
                for(int i = 0; val[i] != '\0'; i++){
                    if (val[i] == '4') objectives[OBJ_CLUE_4] = true;
                    else if (val[i] == '2') objectives[OBJ_CLUE_2] = true;
                    else if (val[i] == '7') objectives[OBJ_CLUE_7] = true;
                    else if (val[i] != ' ' && val[i] != ',') return false;
                }
            }
        }else if (stringEquals(key, "CABINET_UNLOCKED")) {
            if (!parseYesNo(val, flag)) return false;
            objectives[OBJ_CABINET_UNLOCKED] = flag;
        }else if (stringEquals(key, "TRAIN_KEY_COLLECTED")) {
            if (!parseYesNo(val, flag)) return false;
            objectives[OBJ_TRAIN_KEY] = flag;
        }else if (stringEquals(key, "FUSE_INSTALLED")) {
            if (!parseYesNo(val, flag)) return false;
            objectives[OBJ_FUSE_INSTALLED] = flag;
        }else if (stringEquals(key, "LIFT_PASS_COLLECTED")) {
            if (!parseYesNo(val, flag)) return false;
            objectives[OBJ_LIFT_PASS] = flag;
        }else if (stringEquals(key, "TRAIN_PREPARED")) {
            if (!parseYesNo(val, flag)) return false;
            objectives[OBJ_TRAIN_PREPARED] = flag;
        }else if (stringEquals(key, "PLAYER_AT_TRAIN")) {
            if (!parseYesNo(val, flag)) return false;
            objectives[OBJ_MISSION_WON] = flag;
        }
    }
    return true;
}


const char* getRoomName(int floor, int room) {
    if (floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR) return "Unknown";
    return ROOM_NAMES[floor - 1][room - 1];
}

bool isClueSymbol(char s){
    return s == ENT_CLUE_4 || s == ENT_CLUE_2 || s == ENT_CLUE_7;
}

static bool isEntitySymbol(char c){
    switch (c){
        case ENT_MASTER_KEY: case ENT_ENERGY_PACK: case ENT_EMERGENCY_TOOLKIT:
        case ENT_CLUE_4: case ENT_FUSE: case ENT_CAT: case ENT_CONTROL_PANEL:
        case ENT_LIFT_PASS: case ENT_PASSENGER: case ENT_MEDICAL_KIT:
        case ENT_EMERGENCY_CARD: case ENT_CLUE_2: case ENT_CLUE_7:
        case ENT_CABINET_TRAIN_KEY: case ENT_CAT_CARRIER: case ENT_OBSERVATION_TOKEN:
            return true;
        default:
            return false;
    }
}

static bool addEntityToRoom(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                            int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR],int f, int r, char symbol){
    if(entityCounts[f][r] >= MAX_ENTITIES_PER_ROOM) return false;
    roomEntities[f][r][entityCounts[f][r]++] = symbol;
    return true;
}

static int findRoomLabels(const char* line, int& floorOut, int labelCols[ROOMS_PER_FLOOR]) {
    int found = 0;
    floorOut = 0;
    int len = (int)std::strlen(line);
    for (int i = 0; i + 4 < len && found < ROOMS_PER_FLOOR; i++) {
        if (line[i] == 'F' && std::isdigit((unsigned char)line[i + 1]) && line[i + 2] == '-' &&
            line[i + 3] == 'R' && std::isdigit((unsigned char)line[i + 4])) {
            int f = line[i + 1] - '0';
            int r = line[i + 4] - '0';
            if (f < 1 || f > NUM_FLOORS || r != found + 1) return -1;
            if (found == 0) floorOut = f;
            else if (f != floorOut) return -1;
            labelCols[found++] = i;
            i += 4;
        }
    }
    return found;
}

static char readConnector(const char* line, int fromCol, int toCol) {
    for (int c = fromCol; c < toCol; c++) {
        char ch = line[c];
        if (ch == 'L' && line[c + 1] == '1') return CONN_LIFT1;
        if (ch == 'D' || ch == 'W' || ch == 'L' || ch == '#') return ch;
    }
    return CONN_NONE;
}

bool loadBuildingMap(const char* filename,char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    
    for(int f = 0; f < NUM_FLOORS; f++){
        for(int r = 0; r < ROOMS_PER_FLOOR - 1; r++) 
            horizontalConn[f][r] = CONN_NONE;
        
        for(int r = 0; r < ROOMS_PER_FLOOR; r++){
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) 
                roomEntities[f][r][e] = ENT_NONE;
            
        }
    }

    if (filename == nullptr) return false;
    ifstream file(filename);
    if (!file.is_open()) return false;

    char line[MAX_LINE_LEN];
    bool floorSeen[NUM_FLOORS] = { false };
    bool expectEntityLine = false;
    int curFloor = 0;
    int cols[ROOMS_PER_FLOOR] = { 0 };

    while(file.good()){
        file.getline(line, MAX_LINE_LEN);
        
        int len = strlen(line);

        if(expectEntityLine){ // entity line
            expectEntityLine = false;
            for(int c = cols[0] - 1; c < len && c <= cols[ROOMS_PER_FLOOR - 1] + 11;c++){
                char ch = line[c];
                if(!isEntitySymbol(ch)) 
                    continue;
                int room = 0;
                for(int k = 0; k < ROOMS_PER_FLOOR; k++) {
                    if (c >= cols[k]-1) 
                        room = k;
                }
                int copies = (ch == ENT_ENERGY_PACK) ? 2 : 1;//energy packs 2
                for(int n = 0; n < copies; n++){
                    if (!addEntityToRoom(roomEntities, entityCounts, curFloor - 1, room, ch)) 
                        return false;
                }
            }
            continue;
        }

        // label line
        int i = 0;
        while(line[i] == ' ') i++;
        if(line[i] != '|')
            continue;
        int floorFound = 0;
        int count = findRoomLabels(line, floorFound, cols);
        if(count != ROOMS_PER_FLOOR)
            continue;

        curFloor = floorFound;
        for(int k = 0; k < ROOMS_PER_FLOOR - 1; k++){
            horizontalConn[curFloor - 1][k] = readConnector(line, cols[k] + 5, cols[k + 1]);
        }
        floorSeen[curFloor - 1] = true;
        expectEntityLine = true;
    }

    for (int f = 0; f < NUM_FLOORS; f++) {
        if (!floorSeen[f]) return false; // map incomplete
    }
    return true;
}

// ---------- reachability ----------

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    if (startFloor < 1 || startFloor > NUM_FLOORS) return false;
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR) return false;

    // Breadth-first search over the static graph (locks / lift power ignored).
    bool visited[NUM_FLOORS][ROOMS_PER_FLOOR] = { { false } };
    int queueF[TOTAL_ROOMS];
    int queueR[TOTAL_ROOMS];
    int head = 0, tail = 0, reached = 0;
    queueF[tail] = startFloor; queueR[tail] = startRoom; tail++;
    visited[startFloor - 1][startRoom - 1] = true;

    while (head < tail) {
        int f = queueF[head];
        int r = queueR[head];
        head++;
        reached++;
        for (int tf = 1; tf <= NUM_FLOORS; tf++) {
            for (int tr = 1; tr <= ROOMS_PER_FLOOR; tr++) {
                char type = CONN_NONE;
                if (visited[tf - 1][tr - 1]) continue;
                if (!isDirectlyConnected(f, r, tf, tr, horizontalConn, type)) continue;
                visited[tf - 1][tr - 1] = true;
                if (tail < TOTAL_ROOMS) { queueF[tail] = tf; queueR[tail] = tr; tail++; }
            }
        }
    }
    return reached == TOTAL_ROOMS;
}
