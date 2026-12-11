#ifndef TOURNAMENT_H
#define TOURNAMENT_H

#include <iostream>
#include "AVLTree.h"
#include "HashTable.h"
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

    void growTeams();
    void growFixtures();

    // our own quicksort - sorts an array of Team pointers in place.
    // sorted by points descending, ties broken by net run rate descending.
    static bool teamComesBefore(const Team* a, const Team* b);
    static void quicksortTeams(Team** arr, int low, int high);
    static int partitionTeams(Team** arr, int low, int high);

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
    void generateRoundRobinFixtures();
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
};

#endif
