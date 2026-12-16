#ifndef FIXTURE_H
#define FIXTURE_H

#include <iostream>
using namespace std;

// One scheduled match. Most fixtures are regular league stage matches
// (stage = "LEAGUE"), but once the league stage is done we also use this
// same struct for the knockout stage: "SF1", "SF2" and "FINAL". Keeping
// one struct for both means fixtures, history and save/load all work the
// same way no matter what stage a match belongs to.
struct Fixture {
    int round;
    string teamA;
    string teamB;
    bool played;
    string stage;

    Fixture() : round(0), played(false), stage("LEAGUE") {}

    Fixture(int r, const string& a, const string& b, const string& fixtureStage = "LEAGUE")
        : round(r), teamA(a), teamB(b), played(false), stage(fixtureStage) {}

    void print() const {
        if (stage != "LEAGUE") {
            cout << "[" << stage << "] ";
        } else {
            cout << "Round " << round << ": ";
        }
        cout << teamA << " vs " << teamB << (played ? " [PLAYED]" : "") << endl;
    }

    string serialize() const {
        return to_string(round) + "|" + teamA + "|" + teamB + "|" +
               (played ? "1" : "0") + "|" + stage;
    }
};

#endif
