#include "FileManager.h"
#include "Player.h"
#include "MatchRecord.h"
#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

static void ensureDataDirectory() {
    fs::create_directories("data");
}

int FileManager::splitLine(const string& line, char delimiter, string outParts[], int maxParts) {
    int count = 0;
    size_t start = 0;

    while (count < maxParts) {
        size_t pos = line.find(delimiter, start);
        if (pos == string::npos) {
            outParts[count++] = line.substr(start);
            break;
        }
        outParts[count++] = line.substr(start, pos - start);
        start = pos + 1;
    }
    return count;
}

void FileManager::savePlayers(Tournament& t, const string& filename) {
    ensureDataDirectory();
    ofstream out(filename);
    if (!out.is_open()) {
        cout << "Could not open " << filename << " for writing." << endl;
        return;
    }

    t.forEachPlayer([&](const Player& p) {
        out << p.serialize() << "\n";
    });

    out.close();
    cout << "Saved " << t.getPlayerCount() << " players to " << filename << endl;
}

void FileManager::loadPlayers(Tournament& t, const string& filename) {
    ifstream in(filename);
    if (!in.is_open()) {
        cout << "No existing player file at " << filename << " (starting fresh)." << endl;
        return;
    }

    string line;
    int loaded = 0;
    while (getline(in, line)) {
        if (line.empty()) continue;
        Player p = Player::deserialize(line);
        t.registerExistingPlayer(p);
        loaded++;
    }

    in.close();
    cout << "Loaded " << loaded << " players from " << filename << endl;
}

void FileManager::saveTeams(Tournament& t, const string& filename) {
    ensureDataDirectory();
    ofstream out(filename);
    if (!out.is_open()) {
        cout << "Could not open " << filename << " for writing." << endl;
        return;
    }

    for (int i = 0; i < t.getTeamCount(); i++) {
        Team* team = t.getTeamAt(i);
        out << "TEAM|" << team->getName() << "\n";
        team->getHistory().forEach([&](const MatchRecord& m) {
            out << "HIST|" << m.serialize() << "\n";
        });
    }

    out.close();
    cout << "Saved " << t.getTeamCount() << " teams to " << filename << endl;
}

void FileManager::loadTeams(Tournament& t, const string& filename) {
    ifstream in(filename);
    if (!in.is_open()) {
        cout << "No existing team file at " << filename << " (starting fresh)." << endl;
        return;
    }

    string line;
    Team* currentTeam = nullptr;
    int teamsLoaded = 0;

    while (getline(in, line)) {
        if (line.empty()) continue;

        if (line.rfind("TEAM|", 0) == 0) {
            string name = line.substr(5);
            currentTeam = t.findOrCreateTeam(name);
            teamsLoaded++;
        } else if (line.rfind("HIST|", 0) == 0 && currentTeam != nullptr) {
            string rest = line.substr(5);
            string parts[6];
            int count = splitLine(rest, '|', parts, 6);
            if (count == 6) {
                string opponent = parts[0];
                int runsScored = stoi(parts[1]);
                int ballsFaced = stoi(parts[2]);
                int runsConceded = stoi(parts[3]);
                int ballsBowled = stoi(parts[4]);
                Outcome outcome = outcomeFromString(parts[5]);
                currentTeam->recordMatchResult(opponent, runsScored, ballsFaced,
                                                runsConceded, ballsBowled, outcome);
            }
        }
    }

    in.close();
    cout << "Loaded " << teamsLoaded << " teams from " << filename << endl;
}

void FileManager::saveFixtures(Tournament& t, const string& filename) {
    ensureDataDirectory();
    ofstream out(filename);
    if (!out.is_open()) {
        cout << "Could not open " << filename << " for writing." << endl;
        return;
    }

    // semi final winners / champion aren't stored on any Fixture, so they
    // get one extra line of their own at the top of the file
    out << "PLAYOFF_STATE|" << t.getSemiWinner1() << "|" << t.getSemiWinner2()
        << "|" << t.getChampion() << "\n";

    for (int i = 0; i < t.getFixtureCount(); i++) {
        out << t.getFixtureAt(i)->serialize() << "\n";
    }

    out.close();
    cout << "Saved " << t.getFixtureCount() << " fixtures to " << filename << endl;
}

void FileManager::loadFixtures(Tournament& t, const string& filename) {
    ifstream in(filename);
    if (!in.is_open()) {
        cout << "No existing fixture file at " << filename << " (starting fresh)." << endl;
        return;
    }

    string line;
    int loaded = 0;
    while (getline(in, line)) {
        if (line.empty()) continue;

        if (line.rfind("PLAYOFF_STATE|", 0) == 0) {
            string rest = line.substr(14);
            string parts[3];
            int count = splitLine(rest, '|', parts, 3);
            if (count == 3) {
                t.setPlayoffState(parts[0], parts[1], parts[2]);
            }
            continue;
        }

        string parts[5];
        int count = splitLine(line, '|', parts, 5);
        if (count == 5) {
            Fixture f(stoi(parts[0]), parts[1], parts[2], parts[4]);
            f.played = (parts[3] == "1");
            t.addFixture(f);
            loaded++;
        }
    }

    in.close();
    cout << "Loaded " << loaded << " fixtures from " << filename << endl;
}

void FileManager::saveAll(Tournament& t) {
    savePlayers(t);
    saveTeams(t);
    saveFixtures(t);
}

void FileManager::loadAll(Tournament& t) {
    loadPlayers(t);
    loadTeams(t);
    loadFixtures(t);
}
