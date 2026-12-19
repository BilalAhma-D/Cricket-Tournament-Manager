#ifndef MATCH_H
#define MATCH_H

#include <iostream>
#include "data_structure/Stack.h"
#include "BallEvent.h"
using namespace std;

// Represents ONE innings of ball by ball scoring. A full match is two of
// these (Tournament handles running both innings back to back and working
// out who won - this class only worries about a single side batting).
//
// Every ball we record gets pushed onto a stack, so "undo last ball" is
// just popping the stack and reversing whatever that ball did. This is
// the actual reason we use a stack here instead of just a counter.
class Match {
private:
    string battingTeam;
    string bowlingTeam;
    int oversLimit;

    int totalRuns;
    int wickets;
    int legalBalls; // only balls that count towards the over (no wides/no-balls)

    // a normal innings allows all 10 wickets, but a real Super Over ends
    // early after just 2 - so this isn't a fixed constant any more, it's
    // set per Match depending on what kind of innings this is
    int maxWickets;

    Stack<BallEvent> ballHistory;

public:
    Match() : oversLimit(20), totalRuns(0), wickets(0), legalBalls(0), maxWickets(10) {}

    // maxWickets defaults to 10 (a normal innings) - pass 2 to model a
    // real Super Over, where the innings ends if 2 wickets fall
    Match(const string& batting, const string& bowling, int overs, int wicketsAllowed = 10)
        : battingTeam(batting), bowlingTeam(bowling), oversLimit(overs),
          totalRuns(0), wickets(0), legalBalls(0), maxWickets(wicketsAllowed) {}

    string getBattingTeam() const { return battingTeam; }
    string getBowlingTeam() const { return bowlingTeam; }

    bool isInningsOver() const {
        int maxLegalBalls = oversLimit * 6;
        return wickets >= maxWickets || legalBalls >= maxLegalBalls;
    }

    // records one ball. Returns false (and does nothing) if the innings
    // has already finished - caller should check isInningsOver() first,
    // but we guard here too so a bad call can't corrupt the score.
    bool playBall(int strikerId, int bowlerId, int runsScored, ExtraType extra, bool isWicket) {
        if (isInningsOver()) return false;

        BallEvent event(strikerId, bowlerId, runsScored, extra, isWicket);

        totalRuns += event.totalTeamRuns();
        if (event.countsAsLegalBall) legalBalls++;
        if (isWicket) wickets++;

        ballHistory.push(event);
        return true;
    }

    // pops the last ball event and reverses its effect on the score.
    // returns the undone event through 'out' so the caller (Tournament/main)
    // can also roll back whatever player stats it had already updated.
    bool undoLastBall(BallEvent& out) {
        if (!ballHistory.pop(out)) return false; // nothing to undo

        totalRuns -= out.totalTeamRuns();
        if (out.countsAsLegalBall) legalBalls--;
        if (out.isWicket) wickets--;

        return true;
    }

    int getTotalRuns() const { return totalRuns; }
    int getWickets() const { return wickets; }
    int getLegalBalls() const { return legalBalls; }

    // overs in the usual cricket "12.3" display format (12 overs, 3 balls)
    string oversString() const {
        int completedOvers = legalBalls / 6;
        int ballsIntoOver = legalBalls % 6;
        return to_string(completedOvers) + "." + to_string(ballsIntoOver);
    }

    int ballsRemaining() const {
        return (oversLimit * 6) - legalBalls;
    }

    void printScore() const {
        cout << battingTeam << ": " << totalRuns << "/" << wickets
             << " (" << oversString() << " overs)" << endl;
    }
};

#endif
