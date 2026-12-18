#ifndef MATCH_RECORD_H
#define MATCH_RECORD_H

#include <iostream>
using namespace std;

// Win, loss, or tie. Used to be just a bool "won", but that can't represent
// a tie properly (a tie isn't a win for one side and a loss for the other -
// it's its own result), so this is its own small type now.
enum class Outcome { WIN, LOSS, TIE };

inline string outcomeToString(Outcome o) {
    if (o == Outcome::WIN) return "W";
    if (o == Outcome::LOSS) return "L";
    return "T";
}

inline Outcome outcomeFromString(const string& s) {
    if (s == "W") return Outcome::WIN;
    if (s == "L") return Outcome::LOSS;
    return Outcome::TIE;
}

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
    Outcome outcome;

    MatchRecord() : runsScored(0), ballsFaced(0), runsConceded(0), ballsBowled(0), outcome(Outcome::LOSS) {}

    MatchRecord(const string& opponent, int scored, int faced, int conceded, int bowled, Outcome result)
        : opponentName(opponent), runsScored(scored), ballsFaced(faced),
          runsConceded(conceded), ballsBowled(bowled), outcome(result) {}

    void print() const {
        string label = (outcome == Outcome::WIN) ? "WON" :
                       (outcome == Outcome::LOSS) ? "LOST" : "TIED";
        cout << "  vs " << opponentName << " -> scored " << runsScored
             << ", conceded " << runsConceded << " -> " << label << endl;
    }

    string serialize() const {
        return opponentName + "|" + to_string(runsScored) + "|" + to_string(ballsFaced) + "|" +
               to_string(runsConceded) + "|" + to_string(ballsBowled) + "|" + outcomeToString(outcome);
    }
};

#endif
