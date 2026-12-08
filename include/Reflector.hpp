#ifndef REFLECTOR_HPP
#define REFLECTOR_HPP

// ♥─────────────────────────────────────────────♥
//   the stationary reflector at the end of the rotor spindle
// ♥─────────────────────────────────────────────♥

#include <array>
#include <string>

class Reflector {
    private:
        std::array<int, 26> m_wiring;
    public:
        Reflector(const std::string& wiring);
        int forward(int input) const;
};

#endif // REFLECTOR_HPP