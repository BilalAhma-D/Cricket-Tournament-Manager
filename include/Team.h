#ifndef TEAM_H
#define TEAM_H

#include <iostream>
#include "data_structure/LinkedList.h"
#include "MatchRecord.h"
using namespace std;

// Everything about one team: its roster (just player ids, the actual Player
// objects live in the Tournament's AVL tree / hash table), its points table
// stats, and its match history (a singly linked list, as required by the spec).
class Team {
private:
    string name;

    // roster is a plain dynamic array of player ids - simple resizable array,
    // we don't need anything fancier since we just add players and loop over them
    int* roster;
    int rosterCount;
    int rosterCapacity;

    int matchesPlayed;
    int wins;
    int losses;
    int ties;

    // these are what net run rate is calculated from
    int totalRunsScored;
    int totalBallsFaced;
    int totalRunsConceded;
    int totalBallsBowled;

    LinkedList<MatchRecord> history;

    void growRoster() {
        int newCap = rosterCapacity * 2;
        int* newRoster = new int[newCap];
        for (int i = 0; i < rosterCount; i++) newRoster[i] = roster[i];
        delete[] roster;
        roster = newRoster;
        rosterCapacity = newCap;
    }

public:
    Team() : roster(nullptr), rosterCount(0), rosterCapacity(0),
              matchesPlayed(0), wins(0), losses(0), ties(0),
              totalRunsScored(0), totalBallsFaced(0),
              totalRunsConceded(0), totalBallsBowled(0) {}

    Team(const string& teamName)
        : name(teamName), rosterCount(0), rosterCapacity(11),
          matchesPlayed(0), wins(0), losses(0), ties(0),
          totalRunsScored(0), totalBallsFaced(0),
          totalRunsConceded(0), totalBallsBowled(0) {
        roster = new int[rosterCapacity];
    }

    // copy constructor / assignment, because we hold a raw pointer (roster)
    Team(const Team& other) { copyFrom(other); }

    Team& operator=(const Team& other) {
        if (this != &other) {
            delete[] roster;
            copyFrom(other);
        }
        return *this;
    }

    ~Team() {
        delete[] roster;
    }

    string getName() const { return name; }

    void addPlayer(int playerId) {
        if (roster == nullptr) {
            rosterCapacity = 11;
            roster = new int[rosterCapacity];
        }
        if (rosterCount == rosterCapacity) growRoster();
        roster[rosterCount++] = playerId;
    }

    int getRosterCount() const { return rosterCount; }
    int getPlayerIdAt(int index) const { return roster[index]; }

    bool hasPlayer(int playerId) const {
        for (int i = 0; i < rosterCount; i++) {
            if (roster[i] == playerId) return true;
        }
        return false;
    }

    // call this once after a match finishes. ballsFaced/ballsBowled only
    // count legal deliveries, which is what overs are based on.
    void recordMatchResult(const string& opponent, int runsScored, int ballsFaced,
                            int runsConceded, int ballsBowled, Outcome outcome) {
        matchesPlayed++;
        if (outcome == Outcome::WIN) wins++;
        else if (outcome == Outcome::LOSS) losses++;
        else ties++;

        totalRunsScored += runsScored;
        totalBallsFaced += ballsFaced;
        totalRunsConceded += runsConceded;
        totalBallsBowled += ballsBowled;

        history.insertEnd(MatchRecord(opponent, runsScored, ballsFaced, runsConceded, ballsBowled, outcome));
    }

    int getPoints() const {
        // standard T20 league scoring (same as PSL): 2 points for a win,
        // 1 point each for a tie/no-result, 0 for a loss
        return wins * 2 + ties * 1;
    }

    int getMatchesPlayed() const { return matchesPlayed; }
    int getWins() const { return wins; }
    int getLosses() const { return losses; }
    int getTies() const { return ties; }

    // Net run rate = (runs scored / overs faced) - (runs conceded / overs bowled).
    // This is the real formula used in actual cricket points tables.
    double getNetRunRate() const {
        double oversFaced = totalBallsFaced / 6.0;
        double oversBowled = totalBallsBowled / 6.0;

        double runRateFor = (oversFaced > 0) ? (totalRunsScored / oversFaced) : 0.0;
        double runRateAgainst = (oversBowled > 0) ? (totalRunsConceded / oversBowled) : 0.0;

        return runRateFor - runRateAgainst;
    }

    const LinkedList<MatchRecord>& getHistory() const { return history; }

    void printHistory() const {
        cout << "Match history for " << name << ":" << endl;
        if (history.isEmpty()) {
            cout << "  (no matches played yet)" << endl;
            return;
        }
        history.forEach([](const MatchRecord& m) { m.print(); });
    }

    void printSummary() const {
        cout << name << " | P:" << matchesPlayed << " W:" << wins << " L:" << losses
             << " T:" << ties << " Pts:" << getPoints() << " NRR:" << getNetRunRate() << endl;
    }

private:
    void copyFrom(const Team& other) {
        name = other.name;
        rosterCount = other.rosterCount;
        rosterCapacity = other.rosterCapacity;
        roster = (rosterCapacity > 0) ? new int[rosterCapacity] : nullptr;
        for (int i = 0; i < rosterCount; i++) roster[i] = other.roster[i];

        matchesPlayed = other.matchesPlayed;
        wins = other.wins;
        losses = other.losses;
        ties = other.ties;
        totalRunsScored = other.totalRunsScored;
        totalBallsFaced = other.totalBallsFaced;
        totalRunsConceded = other.totalRunsConceded;
        totalBallsBowled = other.totalBallsBowled;
        history = other.history;
    }
};

#endif
