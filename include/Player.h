#ifndef PLAYER_H
#define PLAYER_H

#include <iostream>
using namespace std;

// Holds everything we track about one player across the tournament.
// Kept as plain fields with getters/setters - nothing fancy needed here,
// the interesting logic lives in the data structures that store these.
class Player {
private:
    int id;
    string name;
    string teamName; // which team this player belongs to

    // batting stats
    int totalRuns;
    int ballsFaced;
    int fours;
    int sixes;

    // bowling stats
    int wickets;
    int ballsBowled;
    int runsConceded;

public:
    Player() : id(0), totalRuns(0), ballsFaced(0), fours(0), sixes(0),
               wickets(0), ballsBowled(0), runsConceded(0) {}

    Player(int playerId, const string& playerName, const string& team)
        : id(playerId), name(playerName), teamName(team),
          totalRuns(0), ballsFaced(0), fours(0), sixes(0),
          wickets(0), ballsBowled(0), runsConceded(0) {}

    int getId() const { return id; }
    string getName() const { return name; }
    string getTeamName() const { return teamName; }

    int getTotalRuns() const { return totalRuns; }
    int getBallsFaced() const { return ballsFaced; }
    int getFours() const { return fours; }
    int getSixes() const { return sixes; }

    int getWickets() const { return wickets; }
    int getBallsBowled() const { return ballsBowled; }
    int getRunsConceded() const { return runsConceded; }

    void setTeamName(const string& team) { teamName = team; }

    // called once per ball this player faces as batsman
    void addBattingBall(int runsScored) {
        ballsFaced++;
        totalRuns += runsScored;
        if (runsScored == 4) fours++;
        if (runsScored == 6) sixes++;
    }

    // called once per legal ball this player bowls
    void addBowlingBall(int runsGiven, bool tookWicket) {
        ballsBowled++;
        runsConceded += runsGiven;
        if (tookWicket) wickets++;
    }

    // undo helpers - needed because scoring supports undoing the last ball,
    // so whatever addBattingBall/addBowlingBall did has to be reversible
    void undoBattingBall(int runsScored) {
        ballsFaced--;
        totalRuns -= runsScored;
        if (runsScored == 4) fours--;
        if (runsScored == 6) sixes--;
    }

    void undoBowlingBall(int runsGiven, bool tookWicket) {
        ballsBowled--;
        runsConceded -= runsGiven;
        if (tookWicket) wickets--;
    }

    double battingStrikeRate() const {
        if (ballsFaced == 0) return 0.0;
        return (totalRuns * 100.0) / ballsFaced;
    }

    double bowlingEconomy() const {
        if (ballsBowled == 0) return 0.0;
        double overs = ballsBowled / 6.0;
        return runsConceded / overs;
    }

    void print() const {
        cout << "ID: " << id << " | " << name << " (" << teamName << ")"
             << " | Runs: " << totalRuns << " | Wickets: " << wickets << endl;
    }

    // used by FileManager to write this player out as one line of text
    string serialize() const {
        return to_string(id) + "|" + name + "|" + teamName + "|" +
               to_string(totalRuns) + "|" + to_string(ballsFaced) + "|" +
               to_string(fours) + "|" + to_string(sixes) + "|" +
               to_string(wickets) + "|" + to_string(ballsBowled) + "|" +
               to_string(runsConceded);
    }
};

#endif
