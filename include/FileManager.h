#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <iostream>
#include "Tournament.h"
using namespace std;

// Handles reading/writing the tournament to plain text files so progress
// isn't lost between runs. Only fstream is used for the actual file work,
// as required by the project rules.
//
// Three files:
//   data/players.txt  - one Player::serialize() line per player
//   data/teams.txt     - team names + their match history (TEAM/HIST lines)
//   data/fixtures.txt  - the round robin schedule, including which fixtures
//                        have already been played
//
// Team stats (matches played, wins, NRR etc.) are NOT stored directly -
// they get rebuilt automatically by replaying each team's match history
// through recordMatchResult() when loading. That way the numbers can never
// drift out of sync with the history that's actually on file.
class FileManager {
public:
    static void savePlayers(Tournament& t, const string& filename = "data/players.txt");
    static void loadPlayers(Tournament& t, const string& filename = "data/players.txt");

    static void saveTeams(Tournament& t, const string& filename = "data/teams.txt");
    static void loadTeams(Tournament& t, const string& filename = "data/teams.txt");

    static void saveFixtures(Tournament& t, const string& filename = "data/fixtures.txt");
    static void loadFixtures(Tournament& t, const string& filename = "data/fixtures.txt");

    // convenience wrappers that do all three at once
    static void saveAll(Tournament& t);
    static void loadAll(Tournament& t);

private:
    // manual string split since vector/stringstream aren't allowed here -
    // fills outParts up to maxParts and returns how many it actually found
    static int splitLine(const string& line, char delimiter, string outParts[], int maxParts);
};

#endif
