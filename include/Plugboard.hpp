#ifndef PLUGBOARD_HPP
#define PLUGBOARD_HPP

// ♥─────────────────────────────────────────────♥
//   handles staticletter swaps and start and stop
// ♥─────────────────────────────────────────────♥
#include <array>
#include <string>
#include <vector>

class Plugboard {
    private:
        std::array<int, 26> m_wiring;
        std::vector<std::pair<char, char>> m_swaps;
    public:
        Plugboard(const std::vector<std::string>& pairs = {});
        int forward(int input) const;
};

#endif // PLUGBOARD_HPP