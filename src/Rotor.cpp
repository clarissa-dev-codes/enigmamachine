#include "Rotor.hpp"
#include <algorithm>
#include <stdexcept>

int Rotor::mod26(int n) {
    return ((n % 26) + 26) % 26;
}

Rotor::Rotor(const std::string& encoding, const std::string& notchChars, char ringChar, char posChar) {
    if (encoding.length() != 26) {
        throw std::invalid_argument("Rotor encoding must be 26 characters.");
    }

    for (int i = 0; i < 26; ++i) {
        int out = encoding[i] - 'A';
        forwardWiring[i] = out;
        backwardWiring[out] = i;
    }

    for (char n : notchChars) {
        notches.push_back(n - 'A');
    }

    ringSetting = ringChar - 'A';
    position = posChar - 'A';
}

void Rotor::setPosition(char posChar) {
    position = posChar - 'A';
}

void Rotor::setRingSetting(char ringChar) {
    ringSetting = ringChar - 'A';
}

char Rotor::getPositionChar() const {
    return static_cast<char>('A' + position);
}

void Rotor::step() {
    position = mod26(position + 1);
}

bool Rotor::isAtNotch() const {
    return std::find(notches.begin(), notches.end(), position) != notches.end();
}

int Rotor::forward(int c) const {
    int shift = position - ringSetting;
    int contactIn = mod26(c + shift);
    int contactOut = forwardWiring[contactIn];
    return mod26(contactOut - shift);
}

int Rotor::backward(int c) const {
    int shift = position - ringSetting;
    int contactIn = mod26(c + shift);
    int contactOut = backwardWiring[contactIn];
    return mod26(contactOut - shift);
}
