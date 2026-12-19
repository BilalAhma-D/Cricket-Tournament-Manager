#include "DatasetGenerator.h"
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <filesystem>

namespace fs = std::filesystem;

void DatasetGenerator::generate(const string& filename, int count) {
    srand((unsigned int)time(nullptr));
    fs::create_directories("data");

    ofstream out(filename);
    if (!out.is_open()) {
        cout << "Could not open " << filename << " for writing." << endl;
        return;
    }

    // small name pools we mix and match - not trying to be exhaustive,
    // just enough variety that 1000 players don't all look identical
    string firstNames[] = {
        "Babar", "Shaheen", "Rizwan", "Fakhar", "Imam", "Shadab", "Naseem",
        "Haris", "Asif", "Azam", "Usman", "Shan", "Hasan", "Mohammad",
        "Saud", "Iftikhar", "Khushdil", "Zaman", "Abrar", "Mohsin",
        "Faheem", "Sahibzada", "Agha", "Salman", "Abdullah"
    };
    int firstCount = sizeof(firstNames) / sizeof(firstNames[0]);

    string lastNames[] = {
        "Khan", "Ahmed", "Ali", "Hussain", "Raza", "Sharif", "Iqbal",
        "Baig", "Farooq", "Malik", "Shah", "Yousuf", "Butt", "Nawaz",
        "Haider", "Javed", "Qureshi", "Sial", "Chaudhry", "Gul"
    };
    int lastCount = sizeof(lastNames) / sizeof(lastNames[0]);

    string teams[] = {
        "Lahore Qalandars", "Karachi Kings", "Islamabad United",
        "Peshawar Zalmi", "Multan Sultans", "Quetta Gladiators"
    };
    int teamCount = sizeof(teams) / sizeof(teams[0]);

    for (int i = 1; i <= count; i++) {
        string name = firstNames[rand() % firstCount] + " " + lastNames[rand() % lastCount];
        string team = teams[rand() % teamCount];

        // rough randomized career stats - good enough to make the
        // leaderboards and points table look like a real tournament
        int runs = rand() % 1200;
        int ballsFaced = runs + (rand() % 80) + 1;
        int fours = rand() % 30;
        int sixes = rand() % 15;
        int wickets = rand() % 40;
        int ballsBowled = wickets * 6 + (rand() % 100);
        int runsConceded = (ballsBowled / 6) * (3 + rand() % 7);

        // same field order as Player::serialize()
        out << i << "|" << name << "|" << team << "|"
            << runs << "|" << ballsFaced << "|" << fours << "|" << sixes << "|"
            << wickets << "|" << ballsBowled << "|" << runsConceded << "\n";
    }

    out.close();
    cout << "Generated " << count << " player records into " << filename << endl;
}
