#pragma once
#include <string>
#include <vector>

struct BombeStop {
    int rotors[3];                         // Left, Middle, Right (1-5)
    char startPos[3];                      // Ground setting (Grundstellung) at message index 0
    int cribOffset;                        // Index in ciphertext where crib matched
    std::vector<std::string> deducedPlugs; // Plugboard pairs deduced from crib
};

class Bombe {
public:
    // Finds all valid crib alignments (where no letter encrypts to itself)
    static std::vector<int> findValidCribOffsets(const std::string& ciphertext, const std::string& crib);

    // Searches all 60 rotor orders x 17,576 positions = 1,054,560 states using OpenMP
    static std::vector<BombeStop> crack(
        const std::string& ciphertext,
        const std::string& crib,
        char reflectorType = 'B'
    );
};
