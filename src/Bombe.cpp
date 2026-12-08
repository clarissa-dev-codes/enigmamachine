#include "Bombe.hpp"
#include <algorithm>
#include <array>
#include <omp.h>
#include <vector>

namespace {
    constexpr int ROTOR_FWD[5][26] = {
        {4,10,12,5,11,6,3,16,21,25,13,19,14,22,24,7,23,20,18,15,0,8,1,17,2,9},   // I
        {0,9,3,10,18,8,17,20,23,1,11,7,22,19,12,2,16,6,25,13,15,24,5,21,14,4},   // II
        {1,3,5,7,9,11,2,15,17,19,23,21,25,13,24,4,8,22,6,0,10,12,20,18,16,14},   // III
        {4,18,14,21,15,25,9,0,24,16,20,8,17,7,23,11,13,5,19,6,10,3,2,12,22,1},    // IV
        {21,25,1,17,6,8,19,24,20,15,18,3,13,7,11,23,0,22,12,9,16,14,5,4,2,10}    // V
    };

    constexpr int NOTCH[5] = {16, 4, 21, 9, 25}; // Q, E, V, J, Z

    constexpr int UKW_B[26] = {24,17,20,7,16,18,11,3,15,23,13,6,14,10,12,8,4,1,5,25,2,22,21,9,0,19};
    constexpr int UKW_C[26] = {5,21,15,9,8,0,14,24,4,3,17,25,23,22,6,2,19,10,20,16,18,1,13,12,7,11};

    struct RotorTables {
        int bwd[5][26];
        RotorTables() {
            for (int r = 0; r < 5; ++r) {
                for (int i = 0; i < 26; ++i) {
                    bwd[r][ROTOR_FWD[r][i]] = i;
                }
            }
        }
    };

    const RotorTables TABLES;

    inline int mod26(int n) {
        int r = n % 26;
        return r < 0 ? r + 26 : r;
    }

    struct LocalEdge {
        int cribIdx; // 0 .. crib.size()-1
        int u;       // Plaintext char (0-25)
        int v;       // Ciphertext char (0-25)
    };

    // Fast stack-based BFS propagation using precomputed scrambler tables
    bool testHypothesisFast(
        int rootLetter,
        int assumedWire,
        const std::vector<std::vector<LocalEdge>>& adj,
        const std::vector<std::array<int, 26>>& scramblerAtStep,
        std::array<int, 26>& plugMap
    ) {
        plugMap.fill(-1);
        int queue[26];
        int head = 0, tail = 0;

        auto assignAndEnqueue = [&](int letter, int wire) -> bool {
            if (plugMap[letter] != -1) return plugMap[letter] == wire;
            if (plugMap[wire] != -1) return plugMap[wire] == letter;
            plugMap[letter] = wire;
            plugMap[wire] = letter;
            queue[tail++] = letter;
            if (wire != letter) {
                queue[tail++] = wire;
            }
            return true;
        };

        if (!assignAndEnqueue(rootLetter, assumedWire)) return false;

        while (head < tail) {
            int curr = queue[head++];
            int currWire = plugMap[curr];

            for (const auto& edge : adj[curr]) {
                int targetLetter = (edge.u == curr) ? edge.v : edge.u;
                int deducedWire = scramblerAtStep[edge.cribIdx][currWire];

                if (plugMap[targetLetter] == -1) {
                    if (!assignAndEnqueue(targetLetter, deducedWire)) return false;
                } else if (plugMap[targetLetter] != deducedWire) {
                    return false; // Contradiction
                }
            }
        }
        return true;
    }
}

std::vector<int> Bombe::findValidCribOffsets(const std::string& ciphertext, const std::string& crib) {
    std::vector<int> offsets;
    if (crib.empty() || crib.size() > ciphertext.size()) return offsets;

    for (size_t offset = 0; offset <= ciphertext.size() - crib.size(); ++offset) {
        bool clash = false;
        for (size_t i = 0; i < crib.size(); ++i) {
            if (ciphertext[offset + i] == crib[i]) {
                clash = true;
                break;
            }
        }
        if (!clash) {
            offsets.push_back(static_cast<int>(offset));
        }
    }
    return offsets;
}

std::vector<BombeStop> Bombe::crack(
    const std::string& ciphertext,
    const std::string& crib,
    char reflectorType
) {
    std::vector<BombeStop> allStops;
    auto validOffsets = findValidCribOffsets(ciphertext, crib);
    const int* reflector = (reflectorType == 'C') ? UKW_C : UKW_B;
    const int cribLen = static_cast<int>(crib.size());

    // Precompute all 60 rotor order permutations
    struct RotorPerm { int L, M, R; };
    std::vector<RotorPerm> perms;
    perms.reserve(60);
    for (int l = 0; l < 5; ++l)
        for (int m = 0; m < 5; ++m)
            if (m != l)
                for (int r = 0; r < 5; ++r)
                    if (r != l && r != m)
                        perms.push_back({l, m, r});

    for (int offset : validOffsets) {
        // Build adjacency list for the crib graph at this offset
        std::vector<std::vector<LocalEdge>> adj(26);
        for (int i = 0; i < cribLen; ++i) {
            int u = crib[i] - 'A';
            int v = ciphertext[offset + i] - 'A';
            adj[u].push_back({i, u, v});
            adj[v].push_back({i, u, v});
        }

        // Pick highest-degree letter as root for fastest contradiction pruning
        int rootLetter = 0;
        for (int c = 1; c < 26; ++c) {
            if (adj[c].size() > adj[rootLetter].size()) rootLetter = c;
        }

        // Parallelize across all 60 rotor permutations x 26 left-rotor start positions (1,560 tasks)
        #pragma omp parallel
        {
            std::vector<BombeStop> localStops;
            std::vector<std::array<int, 26>> scramblerAtStep(cribLen);
            std::array<int, 26> plugMap;

            #pragma omp for collapse(2) schedule(dynamic, 1)
            for (size_t permIdx = 0; permIdx < perms.size(); ++permIdx) {
                for (int startL = 0; startL < 26; ++startL) {
                    int rL = perms[permIdx].L;
                    int rM = perms[permIdx].M;
                    int rR = perms[permIdx].R;

                    for (int startM = 0; startM < 26; ++startM) {
                        for (int startR = 0; startR < 26; ++startR) {
                            int pL = startL, pM = startM, pR = startR;

                            // Step rotors from message start (0) up to offset - 1
                            for (int s = 0; s < offset; ++s) {
                                bool midNotch = (pM == NOTCH[rM]);
                                bool rightNotch = (pR == NOTCH[rR]);
                                if (midNotch) {
                                    pL = (pL + 1) % 26;
                                    pM = (pM + 1) % 26;
                                } else if (rightNotch) {
                                    pM = (pM + 1) % 26;
                                }
                                pR = (pR + 1) % 26;
                            }

                            // Precompute the 26-letter scrambler mapping for each character in the crib
                            for (int i = 0; i < cribLen; ++i) {
                                bool midNotch = (pM == NOTCH[rM]);
                                bool rightNotch = (pR == NOTCH[rR]);
                                if (midNotch) {
                                    pL = (pL + 1) % 26;
                                    pM = (pM + 1) % 26;
                                } else if (rightNotch) {
                                    pM = (pM + 1) % 26;
                                }
                                pR = (pR + 1) % 26;

                                for (int c = 0; c < 26; ++c) {
                                    int sig = mod26(ROTOR_FWD[rR][mod26(c + pR)] - pR);
                                    sig = mod26(ROTOR_FWD[rM][mod26(sig + pM)] - pM);
                                    sig = mod26(ROTOR_FWD[rL][mod26(sig + pL)] - pL);
                                    sig = reflector[sig];
                                    sig = mod26(TABLES.bwd[rL][mod26(sig + pL)] - pL);
                                    sig = mod26(TABLES.bwd[rM][mod26(sig + pM)] - pM);
                                    sig = mod26(TABLES.bwd[rR][mod26(sig + pR)] - pR);
                                    scramblerAtStep[i][c] = sig;
                                }
                            }

                            // Test all 26 plugboard hypotheses for rootLetter
                            for (int wire = 0; wire < 26; ++wire) {
                                if (testHypothesisFast(rootLetter, wire, adj, scramblerAtStep, plugMap)) {
                                    std::vector<std::string> plugs;
                                    for (int a = 0; a < 26; ++a) {
                                        if (plugMap[a] > a) {
                                            std::string pair;
                                            pair.push_back(static_cast<char>('A' + a));
                                            pair.push_back(static_cast<char>('A' + plugMap[a]));
                                            plugs.push_back(pair);
                                        }
                                    }

                                    localStops.push_back({
                                        {rL + 1, rM + 1, rR + 1},
                                        {static_cast<char>('A' + startL),
                                         static_cast<char>('A' + startM),
                                         static_cast<char>('A' + startR)},
                                        offset,
                                        std::move(plugs)
                                    });
                                    break;
                                }
                            }
                        }
                    }
                }
            }

            #pragma omp critical
            {
                allStops.insert(allStops.end(), localStops.begin(), localStops.end());
            }
        }
    }

    return allStops;
}
