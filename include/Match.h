#ifndef MATCH_H
#define MATCH_H

#include <iostream>
#include "Stack.h"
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

    static const int MAX_WICKETS = 10;

    Stack<BallEvent> ballHistory;

public:
    Match() : oversLimit(20), totalRuns(0), wickets(0), legalBalls(0) {}

    Match(const string& batting, const string& bowling, int overs)
        : battingTeam(batting), bowlingTeam(bowling), oversLimit(overs),
          totalRuns(0), wickets(0), legalBalls(0) {}

    string getBattingTeam() const { return battingTeam; }
    string getBowlingTeam() const { return bowlingTeam; }

    bool isInningsOver() const {
        int maxLegalBalls = oversLimit * 6;
        return wickets >= MAX_WICKETS || legalBalls >= maxLegalBalls;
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
