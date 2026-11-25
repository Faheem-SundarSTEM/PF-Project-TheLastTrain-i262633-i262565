#include "level.h"
#include "util.h"

// Modular implementation using primitive arrays for map parsing and verification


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
        getline(file, line);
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
                if (!parseRoomToken(val, f, r)) return false;
                playerFloor = f;
                playerRoom = r;
            }
        }else if (stringEquals(key, "INITIAL_ENERGY")){
            energy = std::atoi(val);
            if (energy < 1 || energy > MAX_ENERGY) return false;
        }else if (stringEquals(key, "INITIAL_TIME")){
            time = std::atoi(val);
            if (time < 1 || time > MAX_TIME) return false;
        }else if (stringEquals(key, "INITIAL_SCORE")){
            score = std::atoi(val);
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
         else if (stringEquals(key, "CAT_RESCUED")){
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
