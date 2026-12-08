#include "Reflector.hpp"
#include <stdexcept>

Reflector::Reflector(const std::string& encoding){
    if (encoding.length() != 26){
        throw std::invalid_argument("Reflector wiring must be 26 characters long.");
    }

    for (int i = 0; i < 26; ++i){
        m_wiring[i] = encoding[i] - 'A';
    }
}

int Reflector::forward(int input) const {
    return m_wiring[input];
}