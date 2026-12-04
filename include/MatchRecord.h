#ifndef MATCH_RECORD_H
#define MATCH_RECORD_H

#include <iostream>
using namespace std;

// One line of a team's match history. We keep this small and just store
// what's needed to print a history line later - the full ball by ball
// detail isn't kept per team, only the result.
struct MatchRecord {
    string opponentName;
    int runsScored;
    int runsConceded;
    bool won;

    MatchRecord() : runsScored(0), runsConceded(0), won(false) {}

    MatchRecord(const string& opponent, int scored, int conceded, bool didWin)
        : opponentName(opponent), runsScored(scored), runsConceded(conceded), won(didWin) {}

    void print() const {
        cout << "  vs " << opponentName << " -> scored " << runsScored
             << ", conceded " << runsConceded << " -> "
             << (won ? "WON" : "LOST") << endl;
    }

    string serialize() const {
        return opponentName + "|" + to_string(runsScored) + "|" +
               to_string(runsConceded) + "|" + (won ? "1" : "0");
    }
};

#endif
