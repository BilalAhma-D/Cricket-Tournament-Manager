#ifndef TOURNAMENT_H
#define TOURNAMENT_H

#include <iostream>
#include "data_structure/AVLTree.h"
#include "data_structure/HashTable.h"
#include "Team.h"
#include "Player.h"
#include "Fixture.h"
using namespace std;

// This is the class that ties everything together. It owns:
//   - an AVL tree of players keyed by id          (search by id)
//   - a hash table mapping player name -> id       (search by name)
//   - a plain dynamic array of teams
//   - a dynamic array of fixtures (the round robin schedule)
//
// The points table sort and the leaderboards are built on top of these
// whenever they're asked for, rather than kept constantly up to date -
// simpler to reason about and good enough for a console app.
class Tournament {
private:
    AVLTree<Player> playersById;
    HashTable<int> nameToId; // player name -> player id

    Team* teams;
    int teamCount;
    int teamCapacity;

    Fixture* fixtures;
    int fixtureCount;
    int fixtureCapacity;

    int nextPlayerId;

    // playoff state - the league stage never touches these, only
    // generatePlayoffs()/recordPlayoffResult() do
    string semiWinner1;
    string semiWinner2;
    string champion;

    void growTeams();
    void growFixtures();
    void applyPlayoffWinner(const string& stage, const string& winner);

    // our own quicksort - sorts an array of Team pointers in place.
    // sorted by points descending, ties broken by net run rate descending.
    static bool teamComesBefore(const Team* a, const Team* b);
    static void quicksortTeams(Team** arr, int low, int high);
    static int partitionTeams(Team** arr, int low, int high);

    // builds a freshly sorted array of Team pointers (points table order).
    // caller owns the returned array and must delete[] it. Shared by
    // printPointsTable() and generatePlayoffs() so both rank teams the
    // exact same way.
    Team** getSortedStandings();

public:
    Tournament();
    ~Tournament();

    // not copying a Tournament anywhere in this project, so disable it
    // rather than writing a deep copy we'll never exercise
    Tournament(const Tournament&) = delete;
    Tournament& operator=(const Tournament&) = delete;

    // --- team & player management ---
    Team* findTeam(const string& teamName);
    Team* findOrCreateTeam(const string& teamName);
    int getTeamCount() const { return teamCount; }
    Team* getTeamAt(int index) { return &teams[index]; }

    // adds a brand new player, auto-assigns the id, registers them in the
    // AVL tree and hash table, and adds them to their team's roster.
    // returns the new player's id.
    int addPlayer(const string& name, const string& teamName);

    Player* findPlayerById(int id);
    Player* findPlayerByName(const string& name);

    int getPlayerCount() const { return playersById.size(); }

    // lets FileManager walk every player without needing to know the AVL
    // tree exists at all - it just gets called once per player, in id order
    template <typename Func>
    void forEachPlayer(Func f) const {
        playersById.inorderTraverse(f);
    }

    // lets the dataset generator / file loader push players back in with
    // ids that already exist, instead of always auto-assigning
    void registerExistingPlayer(const Player& p);

    // --- fixtures (circular queue based round robin) ---
    // doubleRoundRobin = true means every team plays every other team
    // TWICE (home and away), like a real PSL style league stage, instead
    // of just once.
    void generateRoundRobinFixtures(bool doubleRoundRobin = false);
    int getFixtureCount() const { return fixtureCount; }
    Fixture* getFixtureAt(int index) { return &fixtures[index]; }
    void printFixtures() const;

    // used only by FileManager when loading a saved fixture list back in -
    // generateRoundRobinFixtures() builds a fresh schedule, this just
    // appends one fixture exactly as it was saved (played flag included)
    void addFixture(const Fixture& f);
    void markFixturePlayed(int index);

    // --- points table ---
    void printPointsTable();

    // --- leaderboards (max heap based) ---
    void printTopRunScorers(int n);
    void printTopWicketTakers(int n);

    // called after a match is played so both teams' points/NRR/history
    // and both batting lineups' stats stay consistent with each other
    void recordMatchResult(const string& teamAName, int teamARuns, int teamABalls,
                            const string& teamBName, int teamBRuns, int teamBBalls);

    // --- playoffs (semi finals + final, PSL style knockout stage) ---
    // needs at least 4 teams - takes the current points table (teamComesBefore
    // ranking, same as the league table) and seeds 1v4 and 2v3, same as a
    // real playoff bracket.
    bool canGeneratePlayoffs() const { return teamCount >= 4; }
    void generatePlayoffs();

    // called after a semi final or the final is played. Does NOT touch
    // any team's points/NRR - playoff results only decide who becomes
    // champion, they never change the league table. Once both semi
    // final winners are known this also creates the FINAL fixture
    // automatically.
    void recordPlayoffResult(const string& stage, const string& teamAName, int teamARuns,
                              const string& teamBName, int teamBRuns,
                              const string& decidedWinner = "");

    void printPlayoffStatus() const;
    string getChampion() const { return champion; }

    // used by FileManager to restore semi final winners after a reload,
    // since fixtures are saved but these three strings aren't
    void setPlayoffState(const string& sw1, const string& sw2, const string& champ);
    string getSemiWinner1() const { return semiWinner1; }
    string getSemiWinner2() const { return semiWinner2; }
};

#endif
