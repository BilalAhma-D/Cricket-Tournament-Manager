#ifndef DATASET_GENERATOR_H
#define DATASET_GENERATOR_H

#include <iostream>
using namespace std;

// Generates a big randomized player dataset so we can actually test that
// the AVL tree / hash table hold up with 1000+ records, not just the
// handful we type in manually while testing. Writes straight to a file in
// the exact same format Player::serialize() uses, so FileManager::loadPlayers
// can read it back in without any changes.
class DatasetGenerator {
public:
    static void generate(const string& filename = "data/generated_players.txt", int count = 1000);
};

#endif
