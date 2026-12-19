// Cricket Tournament Manager (PSL Style) - CS216L semester project
//
// This file is just the menu - all the actual logic (data structures,
// Tournament, Match, FileManager etc.) lives in include/ and src/.
// main.cpp's job is to ask the user what they want to do and call the
// right function on the Tournament object.

#include <iostream>
#include <cstdlib>
#include "Tournament.h"
#include "FileManager.h"
#include "DatasetGenerator.h"
#include "Match.h"
#include "BallEvent.h"
using namespace std;

// a real T20 side fields 11 players, so a team needs at least that many
// registered before it's allowed to play a match
const int MIN_SQUAD_SIZE = 11;

// ---------- small input helpers ----------
// Every single thing the user types goes through one of these two
// functions. That way bad input (letters where we expect a number, empty
// lines, out of range choices) gets caught in one place instead of
// crashing cin somewhere deep in a menu handler.

int readInt(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        cin >> value;
        if (cin.eof()) {
            // input has genuinely run out (e.g. user hit Ctrl+D, or input
            // was piped from a file) - there's nothing left to retry with,
            // so exit cleanly instead of spinning in this loop forever
            cout << "\nNo more input available, exiting.\n";
            exit(0);
        }
        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "That's not a number, try again.\n";
            continue;
        }
        cin.ignore(10000, '\n'); // eat the leftover newline so getline works next
        return value;
    }
}

int readIntInRange(const string& prompt, int lo, int hi) {
    while (true) {
        int v = readInt(prompt);
        if (v < lo || v > hi) {
            cout << "Please enter a number between " << lo << " and " << hi << ".\n";
            continue;
        }
        return v;
    }
}

string readLine(const string& prompt) {
    string line;
    while (true) {
        cout << prompt;
        getline(cin, line);
        if (cin.eof()) {
            cout << "\nNo more input available, exiting.\n";
            exit(0);
        }
        if (line.empty()) {
            cout << "That can't be empty, try again.\n";
            continue;
        }
        return line;
    }
}

bool readYesNo(const string& prompt) {
    int v = readIntInRange(prompt + " (1 = yes, 0 = no): ", 0, 1);
    return v == 1;
}

// ---------- menu handlers ----------

void handleAddTeam(Tournament& t) {
    string name = readLine("Team name: ");
    Team* team = t.findOrCreateTeam(name);
    cout << "Team \"" << team->getName() << "\" is ready.\n";
}

void handleAddPlayer(Tournament& t) {
    if (t.getTeamCount() == 0) {
        cout << "Add at least one team first (menu option 1).\n";
        return;
    }

    string name = readLine("Player name: ");
    string teamName = readLine("Team name (existing or new): ");

    int id = t.addPlayer(name, teamName);
    cout << name << " added with player ID " << id << ".\n";
}

void handleSearchById(Tournament& t) {
    int id = readInt("Enter player ID: ");
    Player* p = t.findPlayerById(id);
    if (p == nullptr) {
        cout << "No player with ID " << id << ".\n";
        return;
    }
    p->print();
}

void handleSearchByName(Tournament& t) {
    string name = readLine("Enter player name: ");
    Player* p = t.findPlayerByName(name);
    if (p == nullptr) {
        cout << "No player named \"" << name << "\".\n";
        return;
    }
    p->print();
}

void handleGenerateFixtures(Tournament& t) {
    if (t.getTeamCount() < 2) {
        cout << "Need at least 2 teams to generate fixtures.\n";
        return;
    }
    cout << "1) Single round robin (every team plays every other team once)\n";
    cout << "2) Double round robin (every team plays every other team twice, PSL style)\n";
    int format = readIntInRange("Choice: ", 1, 2);

    t.generateRoundRobinFixtures(format == 2);
    t.printFixtures();
}

void handleViewFixtures(Tournament& t) {
    t.printFixtures();
}

void handleGeneratePlayoffs(Tournament& t) {
    if (!t.canGeneratePlayoffs()) {
        cout << "Need at least 4 teams in the points table to start playoffs.\n";
        return;
    }
    t.generatePlayoffs();
}

void handleViewPlayoffs(Tournament& t) {
    t.printPlayoffStatus();
}

void handlePointsTable(Tournament& t) {
    t.printPointsTable();
}

void handleLeaderboards(Tournament& t) {
    if (t.getPlayerCount() == 0) {
        cout << "No players registered yet - add some players first (option 2).\n";
        return;
    }
    int n = readIntInRange("How many players to show (1-20): ", 1, 20);
    t.printTopRunScorers(n);
    t.printTopWicketTakers(n);
}

void handleTeamHistory(Tournament& t) {
    if (t.getTeamCount() == 0) {
        cout << "No teams registered yet - add a team first (option 1).\n";
        return;
    }

    // show the user what teams actually exist instead of making them guess
    // the exact spelling, same idea as picking a player ID off a list
    cout << "Teams:\n";
    for (int i = 0; i < t.getTeamCount(); i++) {
        cout << "  " << t.getTeamAt(i)->getName() << "\n";
    }

    string name = readLine("Team name: ");
    Team* team = t.findTeam(name);
    if (team == nullptr) {
        cout << "No team named \"" << name << "\".\n";
        return;
    }
    team->printHistory();
}

void handleGenerateDataset(Tournament& t) {
    int count = readIntInRange("How many players to generate (1000-5000): ", 1000, 5000);
    DatasetGenerator::generate("data/generated_players.txt", count);

    if (readYesNo("Load the generated players into the tournament right now?")) {
        FileManager::loadPlayers(t, "data/generated_players.txt");
    }
}

void handleSaveAll(Tournament& t) {
    FileManager::saveAll(t);
}

void handleLoadAll(Tournament& t) {
    FileManager::loadAll(t);
}

// picks up one ball's worth of input from the user and feeds it to both
// the innings (for the score) and the two Player objects (for their
// personal stats) - undo has to reverse both halves the same way.
// returns false only when the user chooses to stop the innings early,
// which is what the main play loop uses to break out.
bool playBallInteractive(Tournament& t, Match& innings, const string& battingTeam, const string& bowlingTeam) {
    cout << "\n";
    innings.printScore();
    cout << "1) Score a ball   2) Undo last ball   3) Stop innings\n";
    int choice = readIntInRange("Choice: ", 1, 3);

    if (choice == 3) {
        return false; // caller stops the loop
    }

    if (choice == 2) {
        BallEvent undone;
        if (!innings.undoLastBall(undone)) {
            cout << "Nothing to undo.\n";
            return true;
        }
        Player* striker = t.findPlayerById(undone.strikerId);
        Player* bowler = t.findPlayerById(undone.bowlerId);
        if (striker != nullptr) striker->undoBattingBall(undone.runsScored);
        if (bowler != nullptr) bowler->undoBowlingBall(undone.runsScored, undone.isWicket);
        cout << "Last ball undone.\n";
        return true;
    }

    // choice == 1, actually score a ball
    int strikerId = readInt("Striker player ID: ");
    Player* striker = t.findPlayerById(strikerId);
    if (striker == nullptr || striker->getTeamName() != battingTeam) {
        cout << "That player ID isn't on " << battingTeam << "'s roster.\n";
        return true;
    }

    int bowlerId = readInt("Bowler player ID: ");
    Player* bowler = t.findPlayerById(bowlerId);
    if (bowler == nullptr || bowler->getTeamName() != bowlingTeam) {
        cout << "That player ID isn't on " << bowlingTeam << "'s roster.\n";
        return true;
    }

    cout << "Extra?  0=none 1=wide 2=no-ball 3=bye 4=leg-bye\n";
    int extraChoice = readIntInRange("Choice: ", 0, 4);
    ExtraType extra = ExtraType::NONE;
    if (extraChoice == 1) extra = ExtraType::WIDE;
    else if (extraChoice == 2) extra = ExtraType::NO_BALL;
    else if (extraChoice == 3) extra = ExtraType::BYE;
    else if (extraChoice == 4) extra = ExtraType::LEG_BYE;

    int runs = readIntInRange("Runs off this ball: ", 0, 6);
    bool wicket = readYesNo("Was it a wicket?");

    bool ok = innings.playBall(strikerId, bowlerId, runs, extra, wicket);
    if (!ok) {
        cout << "Innings is already over, this ball was not recorded.\n";
        return true;
    }

    // byes/leg-byes aren't credited to the batsman's personal runs, but
    // every other case (including wides, which the bowler still "faces")
    // updates both players the same way the innings score just did
    int batterRuns = (extra == ExtraType::BYE || extra == ExtraType::LEG_BYE) ? 0 : runs;
    striker->addBattingBall(batterRuns);
    bowler->addBowlingBall(runs, wicket);
    return true;
}

string playSuperOver(Tournament& t, const string& teamAName, const string& teamBName) {
    int superOverNumber = 1;
    string firstBattingTeam = teamBName; // original second innings bats first

    while (true) {
        cout << "\n--- Super Over " << superOverNumber << " ---\n";
        cout << firstBattingTeam << " bats first.\n";

        string secondBattingTeam = (firstBattingTeam == teamAName) ? teamBName : teamAName;

        Match firstSuper(firstBattingTeam, secondBattingTeam, 1, 2);
        while (!firstSuper.isInningsOver()) {
            if (!playBallInteractive(t, firstSuper, firstBattingTeam, secondBattingTeam)) break;
        }
        firstSuper.printScore();

        int target = firstSuper.getTotalRuns() + 1;
        cout << secondBattingTeam << " needs " << target << " to win the Super Over.\n";

        Match secondSuper(secondBattingTeam, firstBattingTeam, 1, 2);
        while (!secondSuper.isInningsOver() && secondSuper.getTotalRuns() < target) {
            if (!playBallInteractive(t, secondSuper, secondBattingTeam, firstBattingTeam)) break;
        }
        secondSuper.printScore();

        int firstRuns = firstSuper.getTotalRuns();
        int secondRuns = secondSuper.getTotalRuns();

        if (secondRuns > firstRuns) {
            cout << secondBattingTeam << " wins Super Over " << superOverNumber << ".\n";
            return secondBattingTeam;
        }
        if (firstRuns > secondRuns) {
            cout << firstBattingTeam << " wins Super Over " << superOverNumber << ".\n";
            return firstBattingTeam;
        }

        cout << "Super Over " << superOverNumber << " is also tied. The teams will play another Super Over.\n";
        firstBattingTeam = secondBattingTeam;
        superOverNumber++;
    }
}

void handlePlayMatch(Tournament& t) {
    if (t.getTeamCount() < 2) {
        cout << "Need at least 2 teams to play a match.\n";
        return;
    }

    string teamAName = readLine("Team batting first: ");
    string teamBName = readLine("Team batting second: ");

    Team* teamAPtr = t.findTeam(teamAName);
    Team* teamBPtr = t.findTeam(teamBName);
    if (teamAPtr == nullptr || teamBPtr == nullptr) {
        cout << "One of those team names doesn't exist yet.\n";
        return;
    }
    if (teamAName == teamBName) {
        cout << "A team can't play itself.\n";
        return;
    }

    // real cricket needs a full XI - don't let a half-built squad take the field
    if (teamAPtr->getRosterCount() < MIN_SQUAD_SIZE) {
        cout << teamAName << " needs at least " << MIN_SQUAD_SIZE << " players to play (currently has "
             << teamAPtr->getRosterCount() << ").\n";
        return;
    }
    if (teamBPtr->getRosterCount() < MIN_SQUAD_SIZE) {
        cout << teamBName << " needs at least " << MIN_SQUAD_SIZE << " players to play (currently has "
             << teamBPtr->getRosterCount() << ").\n";
        return;
    }

    // find out if this is actually a scheduled fixture (and if so, which
    // stage it belongs to) - a league match affects the points table, a
    // playoff match only decides who advances
    Fixture* matchedFixture = nullptr;
    int matchedFixtureIndex = -1;
    for (int i = 0; i < t.getFixtureCount(); i++) {
        Fixture* f = t.getFixtureAt(i);
        if (!f->played &&
            ((f->teamA == teamAName && f->teamB == teamBName) ||
             (f->teamA == teamBName && f->teamB == teamAName))) {
            matchedFixture = f;
            matchedFixtureIndex = i;
            break;
        }
    }
    string stage = (matchedFixture != nullptr) ? matchedFixture->stage : "LEAGUE";

    int overs = readIntInRange("Overs per innings (1-20): ", 1, 20);

    cout << "\n--- First innings: " << teamAName << " batting ---\n";
    Match innings1(teamAName, teamBName, overs);
    while (!innings1.isInningsOver()) {
        if (!playBallInteractive(t, innings1, teamAName, teamBName)) break;
    }
    cout << "\n" << teamAName << " innings closed.\n";
    innings1.printScore();

    int target = innings1.getTotalRuns() + 1;
    cout << "\n--- Second innings: " << teamBName << " needs " << target << " to win ---\n";
    Match innings2(teamBName, teamAName, overs);
    while (!innings2.isInningsOver() && innings2.getTotalRuns() < target) {
        if (!playBallInteractive(t, innings2, teamBName, teamAName)) break;
    }
    cout << "\n" << teamBName << " innings closed.\n";
    innings2.printScore();

    int runs1 = innings1.getTotalRuns();
    int runs2 = innings2.getTotalRuns();

    cout << "\n--- RESULT ---\n";
    if (runs1 > runs2) {
        cout << teamAName << " won by " << (runs1 - runs2) << " runs.\n";
    } else if (runs2 > runs1) {
        cout << teamBName << " won by " << (10 - innings2.getWickets()) << " wickets.\n";
    } else {
        cout << "Match tied.\n";
    }

    if (stage == "LEAGUE") {
        // regular league match - this is what the points table is built from
        t.recordMatchResult(teamAName, runs1, innings1.getLegalBalls(),
                             teamBName, runs2, innings2.getLegalBalls());
    } else {
        // SF1 / SF2 / FINAL - Super Over decides who advances, and results
        // must never touch any team's points or NRR.
        string decidedWinner;
        if (runs1 == runs2) {
            decidedWinner = playSuperOver(t, teamAName, teamBName);
        }
        t.recordPlayoffResult(stage, teamAName, runs1, teamBName, runs2, decidedWinner);
    }

    if (matchedFixtureIndex != -1) {
        t.markFixturePlayed(matchedFixtureIndex);
    }
}

void printMenu() {
    cout << "\n========== CRICKET TOURNAMENT MANAGER ==========\n";
    cout << " 1. Add / register a team\n";
    cout << " 2. Add a player\n";
    cout << " 3. Search player by ID (AVL tree)\n";
    cout << " 4. Search player by name (hash table)\n";
    cout << " 5. Generate round robin fixtures\n";
    cout << " 6. View fixtures\n";
    cout << " 7. Play a match (ball by ball)\n";
    cout << " 8. View points table\n";
    cout << " 9. View leaderboards\n";
    cout << "10. View a team's match history\n";
    cout << "11. Generate sample dataset (1000+ players)\n";
    cout << "12. Save tournament to file\n";
    cout << "13. Load tournament from file\n";
    cout << "14. Start playoffs (semi finals, top 4 from points table)\n";
    cout << "15. View playoff status\n";
    cout << " 0. Exit\n";
    cout << "=================================================\n";
}

int main() {
    Tournament tournament;

    cout << "Welcome to the Cricket Tournament Manager.\n";
    if (readYesNo("Load previously saved tournament data?")) {
        FileManager::loadAll(tournament);
    }

    bool running = true;
    while (running) {
        printMenu();
        int choice = readIntInRange("Choose an option: ", 0, 15);

        switch (choice) {
            case 1: handleAddTeam(tournament); break;
            case 2: handleAddPlayer(tournament); break;
            case 3: handleSearchById(tournament); break;
            case 4: handleSearchByName(tournament); break;
            case 5: handleGenerateFixtures(tournament); break;
            case 6: handleViewFixtures(tournament); break;
            case 7: handlePlayMatch(tournament); break;
            case 8: handlePointsTable(tournament); break;
            case 9: handleLeaderboards(tournament); break;
            case 10: handleTeamHistory(tournament); break;
            case 11: handleGenerateDataset(tournament); break;
            case 12: handleSaveAll(tournament); break;
            case 13: handleLoadAll(tournament); break;
            case 14: handleGeneratePlayoffs(tournament); break;
            case 15: handleViewPlayoffs(tournament); break;
            case 0:
                if (readYesNo("Save before exiting?")) {
                    FileManager::saveAll(tournament);
                }
                running = false;
                break;
        }
    }

    cout << "Goodbye.\n";
    return 0;
}
