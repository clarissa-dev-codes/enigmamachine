#include "EnigmaMachine.hpp"
#include <cctype>

EnigmaMachine::EnigmaMachine(Rotor left, Rotor middle, Rotor right, Reflector reflector, Plugboard plugboard,
                             std::optional<Rotor> fourth)
    : fourth(fourth), left(left), middle(middle), right(right), reflector(reflector), plugboard(plugboard) {}

void EnigmaMachine::stepRotors() {
    bool middleAtNotch = middle.isAtNotch();
    bool rightAtNotch = right.isAtNotch();

    // Double-stepping mechanism (fourth rotor never steps)
    if (middleAtNotch) {
        left.step();
        middle.step();
    } else if (rightAtNotch) {
        middle.step();
    }

    right.step();
}

char EnigmaMachine::encryptChar(char c) {
    stepRotors();

    int signal = c - 'A';

    // 1. Plugboard (In)
    signal = plugboard.forward(signal);

    // 2. Forward pass: Right -> Middle -> Left -> (Optional 4th)
    signal = right.forward(signal);
    signal = middle.forward(signal);
    signal = left.forward(signal);
    if (fourth.has_value()) {
        signal = fourth->forward(signal);
    }

    // 3. Reflector
    signal = reflector.forward(signal);

    // 4. Backward pass: (Optional 4th) -> Left -> Middle -> Right
    if (fourth.has_value()) {
        signal = fourth->backward(signal);
    }
    signal = left.backward(signal);
    signal = middle.backward(signal);
    signal = right.backward(signal);

    // 5. Plugboard (Out)
    signal = plugboard.forward(signal);

    return static_cast<char>('A' + signal);
}

std::string EnigmaMachine::getWindowReadout() const {
    std::string readout;
    if (fourth.has_value()) {
        readout += "[";
        readout.push_back(fourth->getPositionChar());
        readout += "] ";
    }
    readout += "[";
    readout.push_back(left.getPositionChar());
    readout += "] [";
    readout.push_back(middle.getPositionChar());
    readout += "] [";
    readout.push_back(right.getPositionChar());
    readout += "]";
    return readout;
}

std::string EnigmaMachine::processMessage(const std::string& message) {
    std::string output;
    for (char c : message) {
        if (std::isalpha(static_cast<unsigned char>(c))) {
            char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            output.push_back(encryptChar(upper));
        }
    }
    return output;
}
