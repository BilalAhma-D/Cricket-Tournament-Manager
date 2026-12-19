#include "Tournament.h"
#include "data_structure/CircularQueue.h"
#include "data_structure/MaxHeap.h"

Tournament::Tournament() {
    teamCapacity = 8;
    teams = new Team[teamCapacity];
    teamCount = 0;

    fixtureCapacity = 16;
    fixtures = new Fixture[fixtureCapacity];
    fixtureCount = 0;

    nextPlayerId = 1;

    semiWinner1 = "";
    semiWinner2 = "";
    champion = "";
}

Tournament::~Tournament() {
    delete[] teams;
    delete[] fixtures;
}

void Tournament::growTeams() {
    int newCap = teamCapacity * 2;
    Team* newTeams = new Team[newCap];
    for (int i = 0; i < teamCount; i++) newTeams[i] = teams[i];
    delete[] teams;
    teams = newTeams;
    teamCapacity = newCap;
}

void Tournament::growFixtures() {
    int newCap = fixtureCapacity * 2;
    Fixture* newFixtures = new Fixture[newCap];
    for (int i = 0; i < fixtureCount; i++) newFixtures[i] = fixtures[i];
    delete[] fixtures;
    fixtures = newFixtures;
    fixtureCapacity = newCap;
}

Team* Tournament::findTeam(const string& teamName) {
    for (int i = 0; i < teamCount; i++) {
        if (teams[i].getName() == teamName) return &teams[i];
    }
    return nullptr;
}

Team* Tournament::findOrCreateTeam(const string& teamName) {
    Team* existing = findTeam(teamName);
    if (existing != nullptr) return existing;

    if (teamCount == teamCapacity) growTeams();
    teams[teamCount] = Team(teamName);
    teamCount++;
    return &teams[teamCount - 1];
}

int Tournament::addPlayer(const string& name, const string& teamName) {
    int id = nextPlayerId++;
    Player p(id, name, teamName);

    playersById.insert(id, p);
    nameToId.insert(name, id);

    Team* team = findOrCreateTeam(teamName);
    team->addPlayer(id);

    return id;
}

void Tournament::registerExistingPlayer(const Player& p) {
    playersById.insert(p.getId(), p);
    nameToId.insert(p.getName(), p.getId());

    // keep the id counter ahead of anything we load in, so new players
    // added later never collide with an id that came from a save file
    if (p.getId() >= nextPlayerId) nextPlayerId = p.getId() + 1;

    Team* team = findOrCreateTeam(p.getTeamName());
    if (!team->hasPlayer(p.getId())) {
        team->addPlayer(p.getId());
    }
}

Player* Tournament::findPlayerById(int id) {
    return playersById.search(id);
}

Player* Tournament::findPlayerByName(const string& name) {
    int* id = nameToId.search(name);
    if (id == nullptr) return nullptr;
    return findPlayerById(*id);
}

// --- round robin fixtures using a circular queue ---
//
// Classic "circle method": put every team in the queue, keep one team
// fixed as the pivot, and after every round rotate the rest of the queue
// by one position. Doing this (teamCount - 1) times pairs everyone with
// everyone exactly once. If the number of teams is odd we add a dummy
// "BYE" team so the pairing math still works, and just skip any fixture
// that involves it.
//
// When doubleRoundRobin is true (every team plays every other team TWICE,
// like a real PSL league stage) we don't touch the circular queue logic
// at all - we just run the single round robin exactly as before, then
// walk back over those same fixtures and add a reverse fixture for each
// one (teams swapped, round numbers continuing on from the first leg).
void Tournament::generateRoundRobinFixtures(bool doubleRoundRobin) {
    fixtureCount = 0; // wipe any previous schedule
    semiWinner1 = "";
    semiWinner2 = "";
    champion = "";

    if (teamCount < 2) {
        cout << "Need at least 2 teams to generate fixtures." << endl;
        return;
    }

    int n = teamCount;
    bool addedBye = false;
    if (n % 2 != 0) {
        n++; // odd team count, we'll pretend there's one extra "BYE" team
        addedBye = true;
    }

    CircularQueue<string> queue(n);
    queue.enqueue(teams[0].getName()); // pivot, this one never moves
    for (int i = 1; i < teamCount; i++) {
        queue.enqueue(teams[i].getName());
    }
    if (addedBye) queue.enqueue("BYE");

    int rounds = n - 1;

    for (int round = 1; round <= rounds; round++) {
        // pair position 0 with position n-1, position 1 with n-2, and so on
        for (int i = 0; i < n / 2; i++) {
            string teamA = queue.at(i);
            string teamB = queue.at(n - 1 - i);

            if (teamA == "BYE" || teamB == "BYE") continue; // nobody plays the bye

            if (fixtureCount == fixtureCapacity) growFixtures();
            fixtures[fixtureCount] = Fixture(round, teamA, teamB);
            fixtureCount++;
        }

        // rotate everyone except the pivot at position 0 - pull out the
        // pivot, rotate the rest of the queue, then put the pivot back on top
        string pivot;
        queue.dequeue(pivot);
        queue.rotate();
        // re-insert pivot at the front: simplest way with our circular queue
        // interface is to dequeue everything, push pivot first, then push
        // the rest back in order
        string rest[32];
        int restCount = 0;
        for (int i = 0; i < n - 1; i++) {
            string val;
            queue.dequeue(val);
            rest[restCount++] = val;
        }
        queue.enqueue(pivot);
        for (int i = 0; i < restCount; i++) queue.enqueue(rest[i]);
    }

    if (doubleRoundRobin) {
        int firstLegCount = fixtureCount; // how many real fixtures the first leg has
        for (int i = 0; i < firstLegCount; i++) {
            Fixture f = fixtures[i];
            Fixture reverseLeg(f.round + rounds, f.teamB, f.teamA); // teams swapped, next block of rounds
            if (fixtureCount == fixtureCapacity) growFixtures();
            fixtures[fixtureCount] = reverseLeg;
            fixtureCount++;
        }
    }
}

void Tournament::addFixture(const Fixture& f) {
    if (fixtureCount == fixtureCapacity) growFixtures();
    fixtures[fixtureCount] = f;
    fixtureCount++;
}

void Tournament::markFixturePlayed(int index) {
    if (index >= 0 && index < fixtureCount) {
        fixtures[index].played = true;
    }
}

void Tournament::printFixtures() const {
    if (fixtureCount == 0) {
        cout << "No fixtures generated yet." << endl;
        return;
    }
    for (int i = 0; i < fixtureCount; i++) {
        fixtures[i].print();
    }
}

// --- points table, sorted with our own quicksort ---

bool Tournament::teamComesBefore(const Team* a, const Team* b) {
    if (a->getPoints() != b->getPoints()) {
        return a->getPoints() > b->getPoints(); // more points ranks higher
    }
    return a->getNetRunRate() > b->getNetRunRate(); // tie -> better NRR ranks higher
}

int Tournament::partitionTeams(Team** arr, int low, int high) {
    Team* pivot = arr[high];
    int i = low - 1;

    for (int j = low; j < high; j++) {
        if (teamComesBefore(arr[j], pivot)) {
            i++;
            Team* temp = arr[i];
            arr[i] = arr[j];
            arr[j] = temp;
        }
    }

    Team* temp = arr[i + 1];
    arr[i + 1] = arr[high];
    arr[high] = temp;

    return i + 1;
}

void Tournament::quicksortTeams(Team** arr, int low, int high) {
    if (low < high) {
        int pivotIndex = partitionTeams(arr, low, high);
        quicksortTeams(arr, low, pivotIndex - 1);
        quicksortTeams(arr, pivotIndex + 1, high);
    }
}

// we only want to sort pointers, not the actual Team objects - no point
// copying the whole roster/history around just to rank teams. Caller
// must delete[] the array this returns.
Team** Tournament::getSortedStandings() {
    Team** sorted = new Team*[teamCount];
    for (int i = 0; i < teamCount; i++) sorted[i] = &teams[i];
    quicksortTeams(sorted, 0, teamCount - 1);
    return sorted;
}

void Tournament::printPointsTable() {
    if (teamCount == 0) {
        cout << "No teams registered yet." << endl;
        return;
    }

    Team** sorted = getSortedStandings();

    cout << "\n--- POINTS TABLE ---" << endl;
    cout << "Pos  Team                  P   W   L   T   Pts   NRR" << endl;
    for (int i = 0; i < teamCount; i++) {
        Team* t = sorted[i];
        cout << (i + 1) << ".   " << t->getName()
             << "  P:" << t->getMatchesPlayed()
             << " W:" << t->getWins()
             << " L:" << t->getLosses()
             << " T:" << t->getTies()
             << " Pts:" << t->getPoints()
             << " NRR:" << t->getNetRunRate() << endl;
    }

    delete[] sorted;
}

// --- leaderboards, built with the max heap ---

struct LeaderStat {
    string name;
    int value;
    LeaderStat() : value(0) {}
    LeaderStat(const string& n, int v) : name(n), value(v) {}
};

void Tournament::printTopRunScorers(int n) {
    auto keyFn = [](const LeaderStat& s) { return s.value; };
    MaxHeap<LeaderStat, decltype(keyFn)> heap(keyFn);

    playersById.inorderTraverse([&](const Player& p) {
        heap.push(LeaderStat(p.getName(), p.getTotalRuns()));
    });

    cout << "\n--- TOP " << n << " RUN SCORERS ---" << endl;
    LeaderStat top[64];
    int actualN = (n > 64) ? 64 : n;
    int gotCount = 0;
    heap.topN(actualN, top, gotCount);
    for (int i = 0; i < gotCount; i++) {
        cout << (i + 1) << ". " << top[i].name << " - " << top[i].value << " runs" << endl;
    }
}

void Tournament::printTopWicketTakers(int n) {
    auto keyFn = [](const LeaderStat& s) { return s.value; };
    MaxHeap<LeaderStat, decltype(keyFn)> heap(keyFn);

    playersById.inorderTraverse([&](const Player& p) {
        heap.push(LeaderStat(p.getName(), p.getWickets()));
    });

    cout << "\n--- TOP " << n << " WICKET TAKERS ---" << endl;
    LeaderStat top[64];
    int actualN = (n > 64) ? 64 : n;
    int gotCount = 0;
    heap.topN(actualN, top, gotCount);
    for (int i = 0; i < gotCount; i++) {
        cout << (i + 1) << ". " << top[i].name << " - " << top[i].value << " wickets" << endl;
    }
}

void Tournament::recordMatchResult(const string& teamAName, int teamARuns, int teamABalls,
                                     const string& teamBName, int teamBRuns, int teamBBalls) {
    Team* teamA = findTeam(teamAName);
    Team* teamB = findTeam(teamBName);
    if (teamA == nullptr || teamB == nullptr) {
        cout << "Could not record result - unknown team." << endl;
        return;
    }

    Outcome outcomeA, outcomeB;
    if (teamARuns > teamBRuns) {
        outcomeA = Outcome::WIN;
        outcomeB = Outcome::LOSS;
    } else if (teamBRuns > teamARuns) {
        outcomeA = Outcome::LOSS;
        outcomeB = Outcome::WIN;
    } else {
        // league stage tie - standard T20 rule, 1 point each, no super over needed
        outcomeA = Outcome::TIE;
        outcomeB = Outcome::TIE;
    }
    teamA->recordMatchResult(teamBName, teamARuns, teamABalls, teamBRuns, teamBBalls, outcomeA);
    teamB->recordMatchResult(teamAName, teamBRuns, teamBBalls, teamARuns, teamABalls, outcomeB);
}

// --- playoffs: semi finals + final, seeded straight off the points table ---
//
// Classic 4-team knockout, same shape PSL and most T20 leagues use for the
// top 4: 1st plays 4th, 2nd plays 3rd, and the two winners meet in the
// final. Nothing here touches Team's points/NRR - the league table is
// frozen the moment the league stage ends, exactly like a real tournament.
void Tournament::generatePlayoffs() {
    if (!canGeneratePlayoffs()) {
        cout << "Need at least 4 teams in the points table to start playoffs." << endl;
        return;
    }

    semiWinner1 = "";
    semiWinner2 = "";
    champion = "";

    Team** standings = getSortedStandings();

    string first = standings[0]->getName();
    string second = standings[1]->getName();
    string third = standings[2]->getName();
    string fourth = standings[3]->getName();

    delete[] standings;

    addFixture(Fixture(0, first, fourth, "SF1"));
    addFixture(Fixture(0, second, third, "SF2"));

    cout << "Playoffs seeded from the points table:" << endl;
    cout << "  SF1: " << first << " (1st) vs " << fourth << " (4th)" << endl;
    cout << "  SF2: " << second << " (2nd) vs " << third << " (3rd)" << endl;
}

void Tournament::recordPlayoffResult(const string& stage, const string& teamAName, int teamARuns,
                                       const string& teamBName, int teamBRuns,
                                       const string& decidedWinner) {
    string winner;

    if (!decidedWinner.empty()) {
        winner = decidedWinner;
    } else if (teamARuns > teamBRuns) {
        winner = teamAName;
    } else if (teamBRuns > teamARuns) {
        winner = teamBName;
    } else {
        cout << "Knockout match tied. A Super Over winner must be supplied." << endl;
        return;
    }

    applyPlayoffWinner(stage, winner);
}

void Tournament::applyPlayoffWinner(const string& stage, const string& winner) {
    if (stage == "SF1") {
        semiWinner1 = winner;
    } else if (stage == "SF2") {
        semiWinner2 = winner;
    } else if (stage == "FINAL") {
        champion = winner;
        cout << "\n*** " << champion << " are the tournament champions! ***" << endl;
        return;
    }

    cout << winner << " advance to the final." << endl;

    // once both semi finals are decided, the final fixture can be created
    if (!semiWinner1.empty() && !semiWinner2.empty()) {
        bool finalAlreadyExists = false;
        for (int i = 0; i < fixtureCount; i++) {
            if (fixtures[i].stage == "FINAL") finalAlreadyExists = true;
        }
        if (!finalAlreadyExists) {
            addFixture(Fixture(0, semiWinner1, semiWinner2, "FINAL"));
            cout << "Final fixture set: " << semiWinner1 << " vs " << semiWinner2 << endl;
        }
    }
}

void Tournament::printPlayoffStatus() const {
    bool anyPlayoffFixture = false;
    for (int i = 0; i < fixtureCount; i++) {
        if (fixtures[i].stage != "LEAGUE") {
            anyPlayoffFixture = true;
            break;
        }
    }

    if (!anyPlayoffFixture) {
        cout << "Playoffs haven't been generated yet." << endl;
        return;
    }

    cout << "\n--- PLAYOFFS ---" << endl;
    for (int i = 0; i < fixtureCount; i++) {
        if (fixtures[i].stage != "LEAGUE") {
            fixtures[i].print();
        }
    }

    if (!champion.empty()) {
        cout << "Champion: " << champion << endl;
    }
}

void Tournament::setPlayoffState(const string& sw1, const string& sw2, const string& champ) {
    semiWinner1 = sw1;
    semiWinner2 = sw2;
    champion = champ;
}
