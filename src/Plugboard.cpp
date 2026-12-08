#include "Plugboard.hpp"
#include <stdexcept>

Plugboard::Plugboard(const std::vector<std::string>& pairs){
    //the default wiring is the identity mapping
    for(int i = 0; i < 26; ++i){
        m_wiring[i] = i;
    }

    for (const auto& pair : pairs){
        if (pair.length() != 2) {
            throw std::invalid_argument("Each pair must consist of exactly two characters.");
        }

        int a = pair[0] - 'A';
        int b = pair[1] - 'A';

        if (a < 0 || a >= 26 || b < 0 || b >= 26) {
            throw std::invalid_argument("Characters must be uppercase letters A-Z.");
        }
        if (m_wiring[a] != a || m_wiring[b] != b) {
            throw std::invalid_argument("Letter already plugged into plugboard.");
        }
        m_wiring[a] = b;
        m_wiring[b] = a;
    }
}

int Plugboard::forward(int input) const {
    return m_wiring[input];
}