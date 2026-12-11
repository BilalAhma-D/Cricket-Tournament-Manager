#include "Tournament.h"
#include "CircularQueue.h"
#include "MaxHeap.h"

Tournament::Tournament() {
    teamCapacity = 8;
    teams = new Team[teamCapacity];
    teamCount = 0;

    fixtureCapacity = 16;
    fixtures = new Fixture[fixtureCapacity];
    fixtureCount = 0;

    nextPlayerId = 1;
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
void Tournament::generateRoundRobinFixtures() {
    fixtureCount = 0; // wipe any previous schedule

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

void Tournament::printPointsTable() {
    if (teamCount == 0) {
        cout << "No teams registered yet." << endl;
        return;
    }

    // we only want to sort pointers, not the actual Team objects - no
    // point copying the whole roster/history around just to print a table
    Team** sorted = new Team*[teamCount];
    for (int i = 0; i < teamCount; i++) sorted[i] = &teams[i];

    quicksortTeams(sorted, 0, teamCount - 1);

    cout << "\n--- POINTS TABLE ---" << endl;
    cout << "Pos  Team                  P   W   L   Pts   NRR" << endl;
    for (int i = 0; i < teamCount; i++) {
        Team* t = sorted[i];
        cout << (i + 1) << ".   " << t->getName()
             << "  P:" << t->getMatchesPlayed()
             << " W:" << t->getWins()
             << " L:" << t->getLosses()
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

    bool teamAWon = teamARuns > teamBRuns;
    // a tie counts as a loss for both in our simple scoring model - a real
    // tournament would need a super over, which is out of scope here
    teamA->recordMatchResult(teamBName, teamARuns, teamABalls, teamBRuns, teamBBalls, teamAWon);
    teamB->recordMatchResult(teamAName, teamBRuns, teamBBalls, teamARuns, teamABalls, !teamAWon);
}
