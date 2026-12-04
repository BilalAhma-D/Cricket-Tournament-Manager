#ifndef BALL_EVENT_H
#define BALL_EVENT_H

#include <iostream>
using namespace std;

// Represents everything that happened on a single ball.
// This is what gets pushed onto the undo stack during live scoring -
// so whatever Match::playBall does, Match::undoLastBall needs to be able
// to exactly reverse it using the info stored here.
enum class ExtraType {
    NONE,
    WIDE,
    NO_BALL,
    BYE,
    LEG_BYE
};

struct BallEvent {
    int strikerId;
    int bowlerId;
    int runsScored;     // runs off the bat (or byes/leg byes runs for extras)
    ExtraType extra;
    bool isWicket;
    bool countsAsLegalBall; // wides and no-balls don't count towards the 6 balls of the over

    BallEvent()
        : strikerId(0), bowlerId(0), runsScored(0), extra(ExtraType::NONE),
          isWicket(false), countsAsLegalBall(true) {}

    BallEvent(int striker, int bowler, int runs, ExtraType extraType, bool wicket)
        : strikerId(striker), bowlerId(bowler), runsScored(runs),
          extra(extraType), isWicket(wicket) {
        countsAsLegalBall = (extraType != ExtraType::WIDE && extraType != ExtraType::NO_BALL);
    }

    // total runs that get added to the team score for this ball
    // (a wide/no-ball always gives at least 1 extra run on top of whatever was run)
    int totalTeamRuns() const {
        if (extra == ExtraType::WIDE || extra == ExtraType::NO_BALL) {
            return 1 + runsScored;
        }
        return runsScored;
    }

    string extraLabel() const {
        switch (extra) {
            case ExtraType::WIDE: return "WD";
            case ExtraType::NO_BALL: return "NB";
            case ExtraType::BYE: return "B";
            case ExtraType::LEG_BYE: return "LB";
            default: return "";
        }
    }
};

#endif
