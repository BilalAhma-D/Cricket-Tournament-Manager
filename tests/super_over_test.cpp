#include <cassert>
#include <iostream>
#include "Match.h"
#include "Team.h"
#include "Tournament.h"

int main() {
    Match super("A", "B", 1, 2);
    super.playBall(1, 2, 1, ExtraType::NONE, false);
    super.playBall(1, 2, 2, ExtraType::NONE, true);
    assert(super.getWickets() == 1);
    assert(super.isInningsOver() == false);

    super.playBall(1, 2, 1, ExtraType::NONE, true);
    assert(super.getWickets() == 2);
    assert(super.isInningsOver());

    Team teamA("A");
    teamA.recordMatchResult("B", 150, 120, 150, 120, Outcome::TIE);
    assert(teamA.getTies() == 1);
    assert(teamA.getMatchesPlayed() == 1);
    assert(teamA.getPoints() == 1);

    Tournament tournament;
    tournament.findOrCreateTeam("A");
    tournament.findOrCreateTeam("B");
    tournament.findOrCreateTeam("C");
    tournament.findOrCreateTeam("D");

    Team* teamBefore = tournament.findTeam("A");
    int matchesBefore = teamBefore->getMatchesPlayed();
    int pointsBefore = teamBefore->getPoints();

    tournament.recordPlayoffResult("SF1", "A", 10, "B", 10);
    assert(tournament.getSemiWinner1().empty());

    tournament.recordPlayoffResult("SF1", "A", 10, "B", 10, "B");
    assert(tournament.getSemiWinner1() == "B");

    tournament.recordPlayoffResult("SF2", "C", 12, "D", 9);
    assert(tournament.getSemiWinner2() == "C");

    bool finalExists = false;
    for (int i = 0; i < tournament.getFixtureCount(); ++i) {
        if (tournament.getFixtureAt(i)->stage == "FINAL") finalExists = true;
    }
    assert(finalExists);

    tournament.recordPlayoffResult("FINAL", "B", 10, "C", 10, "C");
    assert(tournament.getChampion() == "C");

    assert(teamBefore->getMatchesPlayed() == matchesBefore);
    assert(teamBefore->getPoints() == pointsBefore);

    cout << "Super Over core tests passed." << endl;
    return 0;
}
