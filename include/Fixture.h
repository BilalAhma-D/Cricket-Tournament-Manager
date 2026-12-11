#ifndef FIXTURE_H
#define FIXTURE_H

#include <iostream>
using namespace std;

// One scheduled match in the round robin. Just holds which round it's in
// and the two team names - nothing more, the actual playing happens later
// through Match/Team when the user picks a fixture to play.
struct Fixture {
    int round;
    string teamA;
    string teamB;
    bool played;

    Fixture() : round(0), played(false) {}

    Fixture(int r, const string& a, const string& b)
        : round(r), teamA(a), teamB(b), played(false) {}

    void print() const {
        cout << "Round " << round << ": " << teamA << " vs " << teamB
             << (played ? " [PLAYED]" : "") << endl;
    }

    string serialize() const {
        return to_string(round) + "|" + teamA + "|" + teamB + "|" + (played ? "1" : "0");
    }
};

#endif
