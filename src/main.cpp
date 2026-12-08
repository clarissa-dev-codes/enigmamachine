#include "Bombe.hpp"
#include "EnigmaMachine.hpp"
#include <cctype>
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace EnigmaHistorical {
    Rotor createRotor(const std::string& id, char ring = 'A', char pos = 'A') {
        if (id == "1" || id == "I")     return Rotor("EKMFLGDQVZNTOWYHXUSPAIBRCJ", "Q", ring, pos);
        if (id == "2" || id == "II")    return Rotor("AJDKSIRUXBLHWTMCQGZNPYFVOE", "E", ring, pos);
        if (id == "3" || id == "III")   return Rotor("BDFHJLCPRTXVZNYEIWGAKMUSQO", "V", ring, pos);
        if (id == "4" || id == "IV")    return Rotor("ESOVPZJAYQUIRHXLNFTGKDCMWB", "J", ring, pos);
        if (id == "5" || id == "V")     return Rotor("VZBRGITYUPSDNHLXAWMJQOFECK", "Z", ring, pos);
        if (id == "6" || id == "VI")    return Rotor("JPGVOUMFYQBENHZRDKASXLICTW", "ZM", ring, pos);
        if (id == "7" || id == "VII")   return Rotor("NZJHGRCXMYSWBOUFAIVLPEKQDT", "ZM", ring, pos);
        if (id == "8" || id == "VIII")  return Rotor("FKQHTLXOCBJSPDZRAMEWNIUYGV", "ZM", ring, pos);
        if (id == "BETA")               return Rotor("LEYJVCNIXWPBQMDRTAKZGFUHOS", "", ring, pos);
        if (id == "GAMMA")              return Rotor("FSOKANUERHMBTIYCWLQPZXVGJD", "", ring, pos);
        throw std::invalid_argument("Unknown rotor identifier: " + id);
    }

    Reflector createReflector(const std::string& type) {
        if (type == "B")      return Reflector("YRUHQSLDPXNGOKMIEBFZCWVJAT");
        if (type == "C")      return Reflector("FVPJIAOYEDRZXWGCTKUQSBNMHL");
        if (type == "B-THIN") return Reflector("ENKQAUYWJICOPBLMDXZVFTHRGS");
        if (type == "C-THIN") return Reflector("RDOBJNTKVEHMLFCWZAXGYIPSUQ");
        throw std::invalid_argument("Unknown reflector: " + type);
    }
}

struct MachineConfig {
    bool isM4 = false;
    std::string reflector = "B";
    std::string fourthRotor = "BETA";
    std::vector<std::string> rotors = {"1", "2", "3"}; // Left, Mid, Right
    std::string rings = "AAA";                         // 3 chars (I/M3) or 4 chars (M4)
    std::string positions = "AAA";                     // 3 chars (I/M3) or 4 chars (M4)
    std::vector<std::string> plugPairs;
};

std::string toUpperTrimmed(const std::string& input) {
    std::string out;
    for (char c : input) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
        }
    }
    return out;
}

std::string sanitizeAlphaOnly(const std::string& input) {
    std::string out;
    for (char c : input) {
        if (std::isalpha(static_cast<unsigned char>(c))) {
            out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
        }
    }
    return out;
}

std::string formatFiveLetterGroups(const std::string& text) {
    std::string formatted;
    for (size_t i = 0; i < text.size(); ++i) {
        if (i > 0 && i % 5 == 0) formatted.push_back(' ');
        formatted.push_back(text[i]);
    }
    return formatted;
}

EnigmaMachine buildMachine(const MachineConfig& cfg) {
    if (cfg.isM4) {
        if (cfg.rings.size() != 4 || cfg.positions.size() != 4) {
            throw std::invalid_argument("M4 requires 4-character rings and positions.");
        }
        return EnigmaMachine(
            EnigmaHistorical::createRotor(cfg.rotors[0], cfg.rings[1], cfg.positions[1]),
            EnigmaHistorical::createRotor(cfg.rotors[1], cfg.rings[2], cfg.positions[2]),
            EnigmaHistorical::createRotor(cfg.rotors[2], cfg.rings[3], cfg.positions[3]),
            EnigmaHistorical::createReflector(cfg.reflector),
            Plugboard(cfg.plugPairs),
            EnigmaHistorical::createRotor(cfg.fourthRotor, cfg.rings[0], cfg.positions[0])
        );
    } else {
        if (cfg.rings.size() != 3 || cfg.positions.size() != 3) {
            throw std::invalid_argument("3-rotor Enigma requires 3-character rings and positions.");
        }
        return EnigmaMachine(
            EnigmaHistorical::createRotor(cfg.rotors[0], cfg.rings[0], cfg.positions[0]),
            EnigmaHistorical::createRotor(cfg.rotors[1], cfg.rings[1], cfg.positions[1]),
            EnigmaHistorical::createRotor(cfg.rotors[2], cfg.rings[2], cfg.positions[2]),
            EnigmaHistorical::createReflector(cfg.reflector),
            Plugboard(cfg.plugPairs)
        );
    }
}

void executeBombeAttack(const std::string& rawCipher, const std::string& rawCrib, char reflectorType = 'B') {
    std::string ciphertext = sanitizeAlphaOnly(rawCipher);
    std::string crib = sanitizeAlphaOnly(rawCrib);

    if (ciphertext.empty() || crib.empty()) {
        std::cout << "Ciphertext and crib must contain alphabetic characters.\n";
        return;
    }

    auto validOffsets = Bombe::findValidCribOffsets(ciphertext, crib);
    std::cout << "\n--- Turing-Welchman Bombe Cryptanalysis ---\n";
    std::cout << "Ciphertext Length : " << ciphertext.size() << " chars\n";
    std::cout << "Known Crib        : " << crib << " (" << crib.size() << " chars)\n";
    std::cout << "Reflector         : UKW-" << reflectorType << "\n";
    std::cout << "Valid Crib Offsets: " << validOffsets.size() << " (after no-self-encryption filter)\n";
    std::cout << "Searching " << (validOffsets.size() * 1054560ULL) << " total rotor/position states...\n";

    auto t0 = std::chrono::high_resolution_clock::now();
    auto stops = Bombe::crack(ciphertext, crib, reflectorType);
    auto t1 = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    std::cout << "Search completed in " << ms << " ms. Found " << stops.size() << " Bombe stop(s):\n\n";

    if (stops.empty()) {
        std::cout << "No valid rotor settings matched this crib. Verify crib spelling, ring settings (AAA), or reflector.\n";
        return;
    }

    size_t displayLimit = stops.size() > 15 ? 15 : stops.size();
    for (size_t i = 0; i < displayLimit; ++i) {
        const auto& stop = stops[i];
        std::cout << "  [STOP #" << (i + 1) << "] Rotors: "
                  << stop.rotors[0] << "-" << stop.rotors[1] << "-" << stop.rotors[2]
                  << " | Start Pos: " << stop.startPos[0] << stop.startPos[1] << stop.startPos[2]
                  << " | Crib Offset: " << stop.cribOffset << "\n";

        std::cout << "            Deduced Plugs : ";
        if (stop.deducedPlugs.empty()) {
            std::cout << "(None)";
        } else {
            for (const auto& p : stop.deducedPlugs) std::cout << p << " ";
        }

        EnigmaMachine candidate(
            EnigmaHistorical::createRotor(std::to_string(stop.rotors[0]), 'A', stop.startPos[0]),
            EnigmaHistorical::createRotor(std::to_string(stop.rotors[1]), 'A', stop.startPos[1]),
            EnigmaHistorical::createRotor(std::to_string(stop.rotors[2]), 'A', stop.startPos[2]),
            EnigmaHistorical::createReflector(std::string(1, reflectorType)),
            Plugboard(stop.deducedPlugs)
        );

        std::cout << "\n            Decrypted Text: " << candidate.processMessage(ciphertext) << "\n\n";
    }

    if (stops.size() > displayLimit) {
        std::cout << "... (" << (stops.size() - displayLimit)
                  << " additional stops omitted; use a longer crib to narrow results)\n";
    }
}

void runBombeDemo() {
    // Simulated intercepted weather broadcast encrypted with secret settings:
    // Rotors: 3 - 1 - 4 | Start Pos: K - O - R | Plugs: AB CD EF GH IJ
    EnigmaMachine enemy(
        EnigmaHistorical::createRotor("3", 'A', 'K'),
        EnigmaHistorical::createRotor("1", 'A', 'O'),
        EnigmaHistorical::createRotor("4", 'A', 'R'),
        EnigmaHistorical::createReflector("B"),
        Plugboard({"AB", "CD", "EF", "GH", "IJ"})
    );

    std::string secretPlaintext = "WETTERBERICHTXNORDOSTXWINDXSECHS";
    std::string interceptedCipher = enemy.processMessage(secretPlaintext);
    std::string knownCrib = "WETTERBERICHT";

    std::cout << "\n[Simulated Intercept]\n";
    std::cout << "Secret Ground Truth : Rotors 3-1-4 | Pos KOR | Plugs AB CD EF GH IJ\n";
    std::cout << "Intercepted Cipher  : " << formatFiveLetterGroups(interceptedCipher) << "\n";

    executeBombeAttack(interceptedCipher, knownCrib, 'B');
}

std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) throw std::runtime_error("Could not open input file: " + path);
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

void writeFile(const std::string& path, const std::string& content) {
    std::ofstream file(path);
    if (!file.is_open()) throw std::runtime_error("Could not open output file: " + path);
    file << content << "\n";
}

void printHelp() {
    std::cout << "Usage: ./enigma [options]\n"
              << "Run without arguments for Interactive CLI mode.\n\n"
              << "Encryption / Decryption Options:\n"
              << "  --m4                  Enable 4-rotor Kriegsmarine M4 mode\n"
              << "  --reflector <REF>     B, C (3-rotor) or B-THIN, C-THIN (M4)\n"
              << "  --fourth <BETA|GAMMA> Fourth thin rotor for M4 mode\n"
              << "  --rotors <R1,R2,R3>   Comma-separated rotors 1-8 (e.g. 2,4,5)\n"
              << "  --rings <CHARS>       Ring settings (3 chars for I/M3, 4 for M4)\n"
              << "  --pos <CHARS>         Start positions (3 chars for I/M3, 4 for M4)\n"
              << "  --plugs <PAIRS>       Comma-separated pairs (e.g. AV,BS,CG)\n"
              << "  --text <STRING>       Direct text to encrypt/decrypt\n"
              << "  --in <FILE>           Read input message from .txt file\n"
              << "  --out <FILE>          Write output message to .txt file\n"
              << "  --nogroup             Output continuous text instead of 5-letter groups\n\n"
              << "Cryptanalysis Options:\n"
              << "  --crack               Run Turing-Welchman Bombe attack using --crib\n"
              << "  --crib <WORD>         Known-plaintext crib (e.g. WETTERBERICHT)\n";
}

int runCommandLine(int argc, char* argv[]) {
    MachineConfig cfg;
    std::string textInput, inFile, outFile, cribInput;
    bool groupOutput = true;
    bool crackMode = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") { printHelp(); return 0; }
        else if (arg == "--m4") { cfg.isM4 = true; if (cfg.reflector == "B") cfg.reflector = "B-THIN"; }
        else if (arg == "--nogroup") { groupOutput = false; }
        else if (arg == "--crack") { crackMode = true; }
        else if (arg == "--crib" && i + 1 < argc) { cribInput = argv[++i]; }
        else if (arg == "--reflector" && i + 1 < argc) { cfg.reflector = toUpperTrimmed(argv[++i]); }
        else if (arg == "--fourth" && i + 1 < argc) { cfg.fourthRotor = toUpperTrimmed(argv[++i]); }
        else if (arg == "--rings" && i + 1 < argc) { cfg.rings = toUpperTrimmed(argv[++i]); }
        else if (arg == "--pos" && i + 1 < argc) { cfg.positions = toUpperTrimmed(argv[++i]); }
        else if (arg == "--text" && i + 1 < argc) { textInput = argv[++i]; }
        else if (arg == "--in" && i + 1 < argc) { inFile = argv[++i]; }
        else if (arg == "--out" && i + 1 < argc) { outFile = argv[++i]; }
        else if (arg == "--rotors" && i + 1 < argc) {
            cfg.rotors.clear();
            std::stringstream ss(toUpperTrimmed(argv[++i]));
            std::string item;
            while (std::getline(ss, item, ',')) cfg.rotors.push_back(item);
        } else if (arg == "--plugs" && i + 1 < argc) {
            cfg.plugPairs.clear();
            std::stringstream ss(toUpperTrimmed(argv[++i]));
            std::string item;
            while (std::getline(ss, item, ',')) {
                if (!item.empty()) cfg.plugPairs.push_back(item);
            }
        } else {
            throw std::invalid_argument("Unknown or incomplete argument: " + arg);
        }
    }

    if (!inFile.empty()) textInput = readFile(inFile);
    if (textInput.empty()) throw std::invalid_argument("No input provided. Use --text or --in.");

    if (crackMode) {
        if (cribInput.empty()) throw std::invalid_argument("Bombe mode requires --crib <KNOWN_PLAINTEXT>.");
        char refChar = (cfg.reflector == "C") ? 'C' : 'B';
        executeBombeAttack(textInput, cribInput, refChar);
        return 0;
    }

    EnigmaMachine machine = buildMachine(cfg);
    std::string rawOut = machine.processMessage(textInput);
    std::string finalOut = groupOutput ? formatFiveLetterGroups(rawOut) : rawOut;

    if (!outFile.empty()) {
        writeFile(outFile, finalOut);
        std::cout << "Saved output to " << outFile << " | Final Rotor Windows: " << machine.getWindowReadout() << "\n";
    } else {
        std::cout << finalOut << "\n";
    }
    return 0;
}

void printConfig(const MachineConfig& cfg, const EnigmaMachine& machine) {
    std::cout << "\n--- Active " << (cfg.isM4 ? "Kriegsmarine M4" : "Enigma I / M3") << " ---\n";
    std::cout << "Live Windows : " << machine.getWindowReadout() << "\n";
    std::cout << "Reflector    : UKW-" << cfg.reflector << "\n";
    std::cout << "Rotors       : " << (cfg.isM4 ? cfg.fourthRotor + " - " : "")
              << cfg.rotors[0] << " - " << cfg.rotors[1] << " - " << cfg.rotors[2] << "\n";
    std::cout << "Rings        : " << cfg.rings << "\n";
    std::cout << "Start Pos    : " << cfg.positions << "\n";
    std::cout << "Plugboard    : ";
    if (cfg.plugPairs.empty()) std::cout << "(None)\n";
    else {
        for (size_t i = 0; i < cfg.plugPairs.size(); ++i)
            std::cout << cfg.plugPairs[i] << (i + 1 < cfg.plugPairs.size() ? " " : "");
        std::cout << "\n";
    }
    std::cout << "-------------------------------------\n";
}

MachineConfig promptConfiguration() {
    MachineConfig cfg;
    std::string line;

    std::cout << "Select Model (1 = 3-Rotor Enigma I/M3, 2 = 4-Rotor Kriegsmarine M4) [default 1]: ";
    std::getline(std::cin, line);
    cfg.isM4 = (toUpperTrimmed(line) == "2");

    if (cfg.isM4) {
        while (true) {
            std::cout << "Select Thin Reflector (B-THIN or C-THIN) [default B-THIN]: ";
            std::getline(std::cin, line);
            std::string clean = toUpperTrimmed(line);
            if (clean.empty() || clean == "B" || clean == "B-THIN") { cfg.reflector = "B-THIN"; break; }
            if (clean == "C" || clean == "C-THIN") { cfg.reflector = "C-THIN"; break; }
            std::cout << "Enter B-THIN or C-THIN.\n";
        }
        while (true) {
            std::cout << "Select 4th Thin Rotor (BETA or GAMMA) [default BETA]: ";
            std::getline(std::cin, line);
            std::string clean = toUpperTrimmed(line);
            if (clean.empty() || clean == "BETA") { cfg.fourthRotor = "BETA"; break; }
            if (clean == "GAMMA") { cfg.fourthRotor = "GAMMA"; break; }
            std::cout << "Enter BETA or GAMMA.\n";
        }
    } else {
        while (true) {
            std::cout << "Select Reflector (B or C) [default B]: ";
            std::getline(std::cin, line);
            std::string clean = toUpperTrimmed(line);
            if (clean.empty() || clean == "B") { cfg.reflector = "B"; break; }
            if (clean == "C") { cfg.reflector = "C"; break; }
            std::cout << "Enter B or C.\n";
        }
    }

    while (true) {
        std::cout << "Enter 3 distinct Rotors 1-8 from Left to Right (e.g. 1 2 3) [default 1 2 3]: ";
        std::getline(std::cin, line);
        if (toUpperTrimmed(line).empty()) { cfg.rotors = {"1", "2", "3"}; break; }
        std::istringstream iss(line);
        int r1, r2, r3;
        if ((iss >> r1 >> r2 >> r3) &&
            r1 >= 1 && r1 <= 8 && r2 >= 1 && r2 <= 8 && r3 >= 1 && r3 <= 8 &&
            r1 != r2 && r1 != r3 && r2 != r3) {
            cfg.rotors = {std::to_string(r1), std::to_string(r2), std::to_string(r3)};
            break;
        }
        std::cout << "Invalid selection. Enter 3 distinct numbers between 1 and 8.\n";
    }

    size_t expectedLen = cfg.isM4 ? 4 : 3;
    std::string defaultLetters(expectedLen, 'A');

    while (true) {
        std::cout << "Enter " << expectedLen << " Ring Settings A-Z [default " << defaultLetters << "]: ";
        std::getline(std::cin, line);
        std::string clean = toUpperTrimmed(line);
        if (clean.empty()) { cfg.rings = defaultLetters; break; }
        bool valid = clean.size() == expectedLen;
        for (char c : clean) if (!std::isalpha(static_cast<unsigned char>(c))) valid = false;
        if (valid) { cfg.rings = clean; break; }
        std::cout << "Enter exactly " << expectedLen << " letters A-Z.\n";
    }

    while (true) {
        std::cout << "Enter " << expectedLen << " Starting Positions A-Z [default " << defaultLetters << "]: ";
        std::getline(std::cin, line);
        std::string clean = toUpperTrimmed(line);
        if (clean.empty()) { cfg.positions = defaultLetters; break; }
        bool valid = clean.size() == expectedLen;
        for (char c : clean) if (!std::isalpha(static_cast<unsigned char>(c))) valid = false;
        if (valid) { cfg.positions = clean; break; }
        std::cout << "Enter exactly " << expectedLen << " letters A-Z.\n";
    }

    while (true) {
        std::cout << "Enter Plugboard pairs separated by spaces (e.g. AV BS CG) [default none]: ";
        std::getline(std::cin, line);
        std::istringstream iss(line);
        std::string token;
        std::vector<std::string> pairs;
        while (iss >> token) {
            std::string upperToken = toUpperTrimmed(token);
            if (!upperToken.empty()) pairs.push_back(upperToken);
        }
        try {
            Plugboard testPlug(pairs);
            cfg.plugPairs = pairs;
            break;
        } catch (const std::invalid_argument& e) {
            std::cout << "Plugboard error: " << e.what() << " Try again.\n";
        }
    }

    return cfg;
}

int main(int argc, char* argv[]) {
    if (argc > 1) {
        try {
            return runCommandLine(argc, argv);
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\nUse --help for usage.\n";
            return 1;
        }
    }

    std::cout << "=== Enigma Historical Simulator & Turing-Welchman Bombe ===\n";
    MachineConfig currentConfig;
    EnigmaMachine machine = buildMachine(currentConfig);
    bool groupOutput = true;

    while (true) {
        printConfig(currentConfig, machine);
        std::cout << "1. Encrypt / Decrypt message (console input)\n";
        std::cout << "2. Encrypt / Decrypt .txt file\n";
        std::cout << "3. Reset rotors to starting positions (" << currentConfig.positions << ")\n";
        std::cout << "4. Configure machine settings (I/M3 or M4)\n";
        std::cout << "5. Load 1941 Operation Barbarossa preset (Enigma I)\n";
        std::cout << "6. Load 1942 U-264 Naval preset (Kriegsmarine M4)\n";
        std::cout << "7. Run Bombe Cryptanalysis Demo (WETTERBERICHT intercept)\n";
        std::cout << "8. Crack custom ciphertext with Bombe (known-plaintext crib)\n";
        std::cout << "9. Toggle 5-letter output grouping (currently " << (groupOutput ? "ON" : "OFF") << ")\n";
        std::cout << "0. Exit\n";
        std::cout << "Choose an option: ";

        std::string choiceLine;
        if (!std::getline(std::cin, choiceLine)) break;
        std::string choice = toUpperTrimmed(choiceLine);

        if (choice == "1") {
            std::cout << "\nStart Windows: " << machine.getWindowReadout() << "\nEnter message: ";
            std::string message;
            std::getline(std::cin, message);

            std::string result = machine.processMessage(message);
            std::cout << "\nOutput:\n" << (groupOutput ? formatFiveLetterGroups(result) : result) << "\n";
            std::cout << "End Windows  : " << machine.getWindowReadout() << "\n";
        } else if (choice == "2") {
            std::cout << "Enter input .txt file path: ";
            std::string inPath;
            std::getline(std::cin, inPath);
            std::cout << "Enter output .txt file path: ";
            std::string outPath;
            std::getline(std::cin, outPath);

            try {
                std::string content = readFile(inPath);
                std::string result = machine.processMessage(content);
                writeFile(outPath, groupOutput ? formatFiveLetterGroups(result) : result);
                std::cout << "File processed successfully! End Windows: " << machine.getWindowReadout() << "\n";
            } catch (const std::exception& e) {
                std::cout << "File error: " << e.what() << "\n";
            }
        } else if (choice == "3") {
            machine = buildMachine(currentConfig);
            std::cout << "\nRotors reset to " << machine.getWindowReadout() << "\n";
        } else if (choice == "4") {
            std::cout << "\n";
            currentConfig = promptConfiguration();
            machine = buildMachine(currentConfig);
        } else if (choice == "5") {
            currentConfig = {false, "B", "BETA", {"2", "4", "5"}, "BUL", "BLA",
                             {"AV", "BS", "CG", "DL", "FU", "HZ", "IN", "KM", "OW", "RX"}};
            machine = buildMachine(currentConfig);
            std::cout << "\nLoaded 1941 Operation Barbarossa preset.\n";
        } else if (choice == "6") {
            currentConfig = {true, "B-THIN", "BETA", {"2", "4", "1"}, "AAAV", "VJNA",
                             {"AT", "BL", "DF", "GJ", "HM", "NW", "OP", "QY", "RZ", "VX"}};
            machine = buildMachine(currentConfig);
            std::cout << "\nLoaded 1942 U-264 Kriegsmarine M4 preset.\n";
        } else if (choice == "7") {
            runBombeDemo();
        } else if (choice == "8") {
            std::cout << "\nEnter ciphertext to crack: ";
            std::string cipher;
            std::getline(std::cin, cipher);

            std::cout << "Enter known-plaintext crib (e.g. WETTERBERICHT): ";
            std::string crib;
            std::getline(std::cin, crib);

            std::cout << "Reflector (B or C) [default B]: ";
            std::string refLine;
            std::getline(std::cin, refLine);
            char refChar = (toUpperTrimmed(refLine) == "C") ? 'C' : 'B';

            executeBombeAttack(cipher, crib, refChar);
        } else if (choice == "9") {
            groupOutput = !groupOutput;
        } else if (choice == "0" || choice == "Q" || choice == "EXIT") {
            break;
        } else {
            std::cout << "\nInvalid option. Enter 0-9.\n";
        }
    }

    return 0;
}
