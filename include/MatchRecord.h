#ifndef MATCH_RECORD_H
#define MATCH_RECORD_H

#include <iostream>
using namespace std;

// One line of a team's match history. Originally this only kept the
// scoreline, but turns out we need balls faced/bowled too so NRR can be
// rebuilt correctly after loading a save file - otherwise reloading a
// tournament would reset everyone's net run rate to zero, which isn't right.
struct MatchRecord {
    string opponentName;
    int runsScored;
    int ballsFaced;
    int runsConceded;
    int ballsBowled;
    bool won;

    MatchRecord() : runsScored(0), ballsFaced(0), runsConceded(0), ballsBowled(0), won(false) {}

    MatchRecord(const string& opponent, int scored, int faced, int conceded, int bowled, bool didWin)
        : opponentName(opponent), runsScored(scored), ballsFaced(faced),
          runsConceded(conceded), ballsBowled(bowled), won(didWin) {}

    void print() const {
        cout << "  vs " << opponentName << " -> scored " << runsScored
             << ", conceded " << runsConceded << " -> "
             << (won ? "WON" : "LOST") << endl;
    }

    string serialize() const {
        return opponentName + "|" + to_string(runsScored) + "|" + to_string(ballsFaced) + "|" +
               to_string(runsConceded) + "|" + to_string(ballsBowled) + "|" + (won ? "1" : "0");
    }
};

#endif
