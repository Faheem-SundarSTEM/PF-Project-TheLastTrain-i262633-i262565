
#include "logger.h"
#include <fstream>
#include <cstring>

using namespace std;


// Save Game State
bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    // Validate basic values
    if (playerFloor < 0 || playerFloor >= NUM_FLOORS ||
        playerRoom < 0 || playerRoom >= ROOMS_PER_FLOOR ||
        energy < 0 || energy > MAX_ENERGY ||
        time < 0 || time > MAX_TIME ||
        score < 0 ||
        inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY ||
        emergencyTripsLeft < 0)
    {
        return false;
    }

    // Check room entity counts
    for (int i = 0; i < NUM_FLOORS; i++)
    {
        for (int j = 0; j < ROOMS_PER_FLOOR; j++)
        {
            if (entityCounts[i][j] < 0 ||
                entityCounts[i][j] > MAX_ENTITIES_PER_ROOM)
            {
                return false;
            }
        }
    }

    ofstream fout(filename);

    if (!fout.is_open())
    {
        return false;
    }

    // Save player position
    fout << "PLAYER " << playerFloor << " " << playerRoom << endl;

    // Save resources
    fout << "RESOURCES " << energy << " "
         << time << " " << score << endl;

    // Save inventory
    fout << "INVENTORY " << inventoryCount << endl;

    for (int i = 0; i < inventoryCount; i++)
    {
        fout << inventory[i] << " ";
    }

    fout << endl;

    // Save emergency trips
    fout << "EMERGENCY " << emergencyTripsLeft << endl;

    // Save objectives
    fout << "OBJECTIVES" << endl;

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        fout << objectives[i] << " ";
    }

    fout << endl;

    // Save room entities
    fout << "ROOMS" << endl;

    for (int i = 0; i < NUM_FLOORS; i++)
    {
        for (int j = 0; j < ROOMS_PER_FLOOR; j++)
        {
            fout << "ROOM " << i << " " << j << " "
                 << entityCounts[i][j] << endl;

            for (int k = 0; k < entityCounts[i][j]; k++)
            {
                fout << roomEntities[i][j][k] << " ";
            }

            fout << endl;
        }
    }

    fout.close();

    return fout.good();
}


// Load Game State
bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ifstream fin(filename);

    if (!fin.is_open())
    {
        return false;
    }

    // Temporary variables prevent partial changes if loading fails
    int tempFloor, tempRoom;
    int tempEnergy, tempTime, tempScore;
    int tempInventoryCount, tempEmergencyTrips;

    char tempInventory[MAX_INVENTORY_CAPACITY];
    bool tempObjectives[NUM_OBJECTIVES];

    char tempRoomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int tempEntityCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

    char label[32];

    // Initialize temporary room entities
    for (int i = 0; i < NUM_FLOORS; i++)
    {
        for (int j = 0; j < ROOMS_PER_FLOOR; j++)
        {
            tempEntityCounts[i][j] = 0;

            for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++)
            {
                tempRoomEntities[i][j][k] = ENT_NONE;
            }
        }
    }

    // Read player position
    if (!(fin >> label) || strcmp(label, "PLAYER") != 0)
    {
        fin.close();
        return false;
    }

    if (!(fin >> tempFloor >> tempRoom))
    {
        fin.close();
        return false;
    }

    // Read resources
    if (!(fin >> label) || strcmp(label, "RESOURCES") != 0)
    {
        fin.close();
        return false;
    }

    if (!(fin >> tempEnergy >> tempTime >> tempScore))
    {
        fin.close();
        return false;
    }

    // Read inventory
    if (!(fin >> label) || strcmp(label, "INVENTORY") != 0)
    {
        fin.close();
        return false;
    }

    if (!(fin >> tempInventoryCount))
    {
        fin.close();
        return false;
    }

    if (tempInventoryCount < 0 ||
        tempInventoryCount > MAX_INVENTORY_CAPACITY)
    {
        fin.close();
        return false;
    }

    for (int i = 0; i < tempInventoryCount; i++)
    {
        if (!(fin >> tempInventory[i]))
        {
            fin.close();
            return false;
        }
    }

    // Read emergency trips
    if (!(fin >> label) || strcmp(label, "EMERGENCY") != 0)
    {
        fin.close();
        return false;
    }

    if (!(fin >> tempEmergencyTrips))
    {
        fin.close();
        return false;
    }

    // Read objectives
    if (!(fin >> label) || strcmp(label, "OBJECTIVES") != 0)
    {
        fin.close();
        return false;
    }

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        int value;

        if (!(fin >> value) || (value != 0 && value != 1))
        {
            fin.close();
            return false;
        }

        tempObjectives[i] = (value == 1);
    }

    // Read room entities
    if (!(fin >> label) || strcmp(label, "ROOMS") != 0)
    {
        fin.close();
        return false;
    }

    for (int i = 0; i < NUM_FLOORS; i++)
    {
        for (int j = 0; j < ROOMS_PER_FLOOR; j++)
        {
            int floorNumber, roomNumber, count;

            if (!(fin >> label) || strcmp(label, "ROOM") != 0)
            {
                fin.close();
                return false;
            }

            if (!(fin >> floorNumber >> roomNumber >> count))
            {
                fin.close();
                return false;
            }

            if (floorNumber != i || roomNumber != j ||
                count < 0 || count > MAX_ENTITIES_PER_ROOM)
            {
                fin.close();
                return false;
            }

            tempEntityCounts[i][j] = count;

            for (int k = 0; k < count; k++)
            {
                if (!(fin >> tempRoomEntities[i][j][k]))
                {
                    fin.close();
                    return false;
                }
            }
        }
    }

    // Validate remaining values
    if (tempFloor < 0 || tempFloor >= NUM_FLOORS ||
        tempRoom < 0 || tempRoom >= ROOMS_PER_FLOOR ||
        tempEnergy < 0 || tempEnergy > MAX_ENERGY ||
        tempTime < 0 || tempTime > MAX_TIME ||
        tempScore < 0 || tempEmergencyTrips < 0)
    {
        fin.close();
        return false;
    }

    fin.close();

    // Restore original game variables
    playerFloor = tempFloor;
    playerRoom = tempRoom;
    energy = tempEnergy;
    time = tempTime;
    score = tempScore;
    inventoryCount = tempInventoryCount;
    emergencyTripsLeft = tempEmergencyTrips;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
    {
        inventory[i] = ENT_NONE;
    }

    for (int i = 0; i < tempInventoryCount; i++)
    {
        inventory[i] = tempInventory[i];
    }

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        objectives[i] = tempObjectives[i];
    }

    for (int i = 0; i < NUM_FLOORS; i++)
    {
        for (int j = 0; j < ROOMS_PER_FLOOR; j++)
        {
            entityCounts[i][j] = tempEntityCounts[i][j];

            for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++)
            {
                roomEntities[i][j][k] = tempRoomEntities[i][j][k];
            }
        }
    }

    return true;
}


// Write Game Summary Report
void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory)
{
    ofstream fout(filename);

    if (!fout.is_open())
    {
        return;
    }

    const char* objectiveNames[NUM_OBJECTIVES] =
    {
        "Master Key",
        "Clue 4",
        "Clue 2",
        "Clue 7",
        "Cabinet Unlocked",
        "Train Key",
        "Fuse Collected",
        "Fuse Installed",
        "Lift Pass",
        "Lift 2 Active",
        "Passenger Rescued",
        "Cat Carrier",
        "Cat Secured",
        "Train Prepared",
        "Mission Won",
        "Mission Failed"
    };

    fout << "====================================" << endl;
    fout << "          THE LAST TRAIN" << endl;
    fout << "          GAME SUMMARY" << endl;
    fout << "====================================" << endl;

    // Victory or defeat
    if (victory)
    {
        fout << "STATUS: VICTORY" << endl;
    }
    else
    {
        fout << "STATUS: DEFEAT" << endl;
    }

    fout << "FINAL SCORE: " << score << endl;
    fout << "REMAINING ENERGY: " << remainingEnergy << endl;
    fout << "REMAINING TIME: " << remainingTime << endl;

    fout << endl;
    fout << "OBJECTIVE STATUS" << endl;
    fout << "------------------------------------" << endl;

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        fout << objectiveNames[i] << ": ";

        if (objectives[i])
        {
            fout << "Completed";
        }
        else
        {
            fout << "Not Completed";
        }

        fout << endl;
    }

    fout << "====================================" << endl;

    fout.close();
}
