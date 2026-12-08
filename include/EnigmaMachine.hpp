#pragma once
#include "Plugboard.hpp"
#include "Reflector.hpp"
#include "Rotor.hpp"
#include <optional>
#include <string>

class EnigmaMachine {
private:
    std::optional<Rotor> fourth; // Beta or Gamma (stationary, M4 only)
    Rotor left;
    Rotor middle;
    Rotor right;
    Reflector reflector;
    Plugboard plugboard;

    void stepRotors();
    char encryptChar(char c);

public:
    EnigmaMachine(Rotor left, Rotor middle, Rotor right, Reflector reflector, Plugboard plugboard,
                  std::optional<Rotor> fourth = std::nullopt);

    std::string getWindowReadout() const;
    std::string processMessage(const std::string& message);
};
