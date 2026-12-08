#pragma once
#include <array>
#include <string>
#include <vector>

class Rotor {
private:
    std::array<int, 26> forwardWiring;
    std::array<int, 26> backwardWiring;
    int position;             // 0-25 (Grundstellung)
    int ringSetting;          // 0-25 (Ringstellung)
    std::vector<int> notches; // Turnover notch positions (empty for Beta/Gamma)

    static int mod26(int n);

public:
    Rotor(const std::string& encoding, const std::string& notchChars, char ringChar = 'A', char posChar = 'A');

    void setPosition(char posChar);
    void setRingSetting(char ringChar);
    char getPositionChar() const;
    void step();
    bool isAtNotch() const;

    int forward(int c) const;
    int backward(int c) const;
};
