#include <iostream>
#include "physics.h"
#include "config.h"
#include "util.h"
using namespace std;

int main(){
    // Test physics functions here
    char test[10] = {'A', 'B', 'C'};
    int cnt = 3;
    bool result1 = addItem(test, cnt, 'D');
    bool result2 = addItem(test, cnt, 'E');
    removeItem(test, cnt, 'B');
    cout << hasItem(test, cnt, 'B') << endl; // expect 1
    cout << result1 << " " << result2 << endl;
    cout << test << " " << cnt << endl;
    int energy = 50, time = 30;
    applyResourceDelta(energy, time, 10, 5);
    cout << energy << " " << time << endl;
    applyResourceDelta(energy, time, 100, 50);
    cout << energy << " " << time << endl;
    cout << "assdf" << endl;

    return 0;
}