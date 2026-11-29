#include "logger.h"
#include "util.h"
#include "level.h"
#include <fstream>
#include <cstring>
#include <cstdlib>
using namespace std;
// File persistence for savegame.txt and game_summary.txt using primitive variables

static const char* const SAVE_MAGIC = "THE_LAST_TRAIN_SAVE_V1";

bool saveGameStateToFile(const char* filename,int playerFloor, int playerRoom,int energy, int time, int score,
const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {

    if (filename == nullptr) return false;
    if (inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY) return false;

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            if (entityCounts[f][r] < 0 ||
                entityCounts[f][r] > MAX_ENTITIES_PER_ROOM) {
                return false;
            }
        }
    }

    ofstream out(filename);
    if (!out.is_open()) return false;

    out << SAVE_MAGIC << "\n";
    out << "FLOOR: " << playerFloor << "\n";
    out << "ROOM: " << playerRoom << "\n";
    out << "ENERGY: " << energy << "\n";
    out << "TIME: " << time << "\n";
    out << "SCORE: " << score << "\n";
    out << "EMERGENCY_TRIPS: " << emergencyTripsLeft << "\n";

    out << "INVENTORY: ";
    for (int i = 0; i < inventoryCount; i++) out << inventory[i];
    out << "\n";

    out << "OBJECTIVES: ";
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        out << (objectives[i] ? '1' : '0');
    }
    out << "\n";

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            out << "ROOM_ITEMS " << (f + 1) << " " << (r + 1) << ": ";

            for (int e = 0; e < entityCounts[f][r]; e++) {
                out << roomEntities[f][r][e];
            }

            out << "\n";
        }
    }

    out << "END\n";
    out.flush();

    return out.good();
}


bool loadGameStateFromFile(const char* filename,
int& playerFloor, int& playerRoom,
int& energy, int& time, int& score,
char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {

    if (filename == nullptr) return false;

    ifstream in(filename);
    if (!in.is_open()) return false;

    // Temporaries: the caller's state is only touched if the whole file is valid.
    int tFloor = 0, tRoom = 0, tEnergy = -1, tTime = -1, tScore = -1, tTrips = -1, tInvCount = 0;

    char tInv[MAX_INVENTORY_CAPACITY] = { 0 };
    bool tObj[NUM_OBJECTIVES] = { false };

    char tEnt[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int tCnt[NUM_FLOORS][ROOMS_PER_FLOOR];
    bool roomSeen[NUM_FLOORS][ROOMS_PER_FLOOR];

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            tCnt[f][r] = 0;
            roomSeen[f][r] = false;

            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
                tEnt[f][r][e] = ENT_NONE;
            }
        }
    }

    char line[MAX_LINE_LEN];

    in.getline(line, MAX_LINE_LEN);
    if (in.fail()) return false;

    trimWhitespace(line);
    if (!stringEquals(line, SAVE_MAGIC)) return false;

    bool sawEnd = false, sawObj = false, sawInv = false;
    bool sawFloor = false, sawRoom = false, sawEnergy = false;
    bool sawTime = false, sawScore = false, sawTrips = false;

    while (in.getline(line, MAX_LINE_LEN)) {
        trimWhitespace(line);

        if (line[0] == '\0') continue;

        if (stringEquals(line, "END")) {
            sawEnd = true;
            break;
        }

        char* colon = std::strchr(line, ':');
        if (colon == nullptr) return false;

        *colon = '\0';

        char* key = line;
        char* val = colon + 1;

        trimWhitespace(key);
        trimWhitespace(val);

        if (stringEquals(key, "FLOOR")) {
            if (sawFloor) return false;
            tFloor = atoi(val);
            sawFloor = true;
        }
        else if (stringEquals(key, "ROOM")) {
            if (sawRoom) return false;
            tRoom = atoi(val);
            sawRoom = true;
        }
        else if (stringEquals(key, "ENERGY")) {
            if (sawEnergy) return false;
            tEnergy = atoi(val);
            sawEnergy = true;
        }
        else if (stringEquals(key, "TIME")) {
            if (sawTime) return false;
            tTime = atoi(val);
            sawTime = true;
        }
        else if (stringEquals(key, "SCORE")) {
            if (sawScore) return false;
            tScore = atoi(val);
            sawScore = true;
        }
        else if (stringEquals(key, "EMERGENCY_TRIPS")) {
            if (sawTrips) return false;
            tTrips = atoi(val);
            sawTrips = true;
        }
        else if (stringEquals(key, "INVENTORY")) {
            if (sawInv) return false;

            int n = (int)strlen(val);
            if (n > MAX_INVENTORY_CAPACITY) return false;

            for (int i = 0; i < n; i++) {
                tInv[i] = val[i];
            }

            tInvCount = n;
            sawInv = true;
        }
        else if (stringEquals(key, "OBJECTIVES")) {
            if (sawObj) return false;

            if ((int)strlen(val) != NUM_OBJECTIVES) return false;

            for (int i = 0; i < NUM_OBJECTIVES; i++) {
                if (val[i] != '0' && val[i] != '1') return false;
                tObj[i] = (val[i] == '1');
            }

            sawObj = true;
        }
        else if (strncmp(key, "ROOM_ITEMS", 10) == 0) {
            int f = 0, r = 0;

            const char* p = key + 10;

            while (*p == ' ') p++;

            if (*p < '1' || *p > '9') return false;
            f = *p++ - '0';

            while (*p == ' ') p++;

            if (*p < '1' || *p > '9') return false;
            r = *p++ - '0';

            while (*p == ' ') p++;
            if (*p != '\0') return false;

            if (f < 1 || f > NUM_FLOORS ||
                r < 1 || r > ROOMS_PER_FLOOR) return false;

            if (roomSeen[f - 1][r - 1]) return false;

            int n = (int)strlen(val);
            if (n > MAX_ENTITIES_PER_ROOM) return false;

            for (int e = 0; e < n; e++) {
                tEnt[f - 1][r - 1][e] = val[e];
            }

            tCnt[f - 1][r - 1] = n;
            roomSeen[f - 1][r - 1] = true;
        }
        else {
            return false;
        }
    }

    // Validate everything before committing
    if (!sawEnd || !sawObj || !sawInv ||
        !sawFloor || !sawRoom || !sawEnergy ||
        !sawTime || !sawScore || !sawTrips) return false;

    if (tFloor < 1 || tFloor > NUM_FLOORS ||
        tRoom < 1 || tRoom > ROOMS_PER_FLOOR) return false;

    if (tEnergy < 0 || tEnergy > MAX_ENERGY ||
        tTime < 0 || tTime > MAX_TIME) return false;

    if (tScore < 0 || tScore > MAX_POSSIBLE_SCORE) return false;
    if (tTrips < 0 || tTrips > EMERGENCY_TRIPS_GRANTED) return false;

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            if (!roomSeen[f][r]) return false;
        }
    }

    playerFloor = tFloor;
    playerRoom = tRoom;
    energy = tEnergy;
    time = tTime;
    score = tScore;
    emergencyTripsLeft = tTrips;
    inventoryCount = tInvCount;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
        inventory[i] = (i < tInvCount) ? tInv[i] : ENT_NONE;
    }

    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        objectives[i] = tObj[i];
    }

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = tCnt[f][r];

            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
                roomEntities[f][r][e] = tEnt[f][r][e];
            }
        }
    }

    return true;
}


static void writeCheck(std::ofstream& out, const char* label, bool done, int points) {
    out << " [" << (done ? 'X' : ' ') << "] " << label;
    if (points > 0) out << " (+" << points << ")";
    out << "\n";
}


void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory,
                            int validActions, int rejectedActions) {
    if (filename == nullptr) return;
    std::ofstream out(filename);
    if (!out.is_open()) return;

    out << "=========================================\n";
    out << "        THE LAST TRAIN - GAME SUMMARY     \n";
    out << "=========================================\n";
    out << "Result            : " << (victory ? "VICTORY" : "DEFEAT") << "\n";
    if (!victory) {
        if (remainingEnergy <= 0) out << "Cause             : Energy depleted\n";
        else if (remainingTime <= 0) out << "Cause             : Time ran out\n";
        else out << "Cause             : Mission abandoned\n";
    }
    out << "Final score       : " << score << " / " << MAX_POSSIBLE_SCORE << "\n";
    out << "Remaining energy  : " << remainingEnergy << "\n";
    out << "Remaining time    : " << remainingTime << "\n";
    out << "\nObjective checklist:\n";
    writeCheck(out, "Master Key collected", objectives[OBJ_MASTER_KEY], SCORE_KEY_COLLECT);
    writeCheck(out, "Clue digit 4 found", objectives[OBJ_CLUE_4], SCORE_CLUE_FOUND);
    writeCheck(out, "Clue digit 2 found", objectives[OBJ_CLUE_2], SCORE_CLUE_FOUND);
    writeCheck(out, "Clue digit 7 found", objectives[OBJ_CLUE_7], SCORE_CLUE_FOUND);
    writeCheck(out, "Cabinet unlocked (427)", objectives[OBJ_CABINET_UNLOCKED], SCORE_CABINET_UNLOCK);
    writeCheck(out, "Train Key acquired", objectives[OBJ_TRAIN_KEY], SCORE_TRAIN_KEY);
    writeCheck(out, "Passenger rescued", objectives[OBJ_PASSENGER_RESCUED], SCORE_RESCUE_PASSENGER);
    writeCheck(out, "Cat secured", objectives[OBJ_CAT_SECURED], SCORE_SECURE_CAT);
    writeCheck(out, "Fuse installed", objectives[OBJ_FUSE_INSTALLED], SCORE_INSTALL_FUSE);
    writeCheck(out, "Lift Pass collected", objectives[OBJ_LIFT_PASS], SCORE_LIFT_PASS);
    writeCheck(out, "Train prepared & boarded", objectives[OBJ_TRAIN_PREPARED], SCORE_PREPARE_TRAIN);
    writeCheck(out, "Full mission victory bonus", objectives[OBJ_MISSION_WON], SCORE_MISSION_VICTORY);
    out << "\nSession audit:\n";
    out << "  Valid (charged) actions : " << validActions << "\n";
    out << "  Rejected actions        : " << rejectedActions << "\n";
}
