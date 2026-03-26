#include "GrammarFileParser.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>

/*
 * Parses a grammar file and constructs a Grammar object.
 *
 * Expected format per line:
 *   NonTerminal -> production1 | production2 | ...
 *
 * Notes:
 *  - Lines starting with '#' are ignored
 *  - '@', 'epsilon', 'EPSILON' are treated as epsilon
 *  - First valid LHS becomes the start symbol
 */

Grammar GrammarFileParser::parse(const std::string& path) {
    std::ifstream input(path);
    if (!input.is_open())
        throw std::runtime_error("Cannot open grammar file: " + path);

    Grammar cfg;
    bool startAssigned = false;

    std::string currentLine;
    int lineIndex = 0;

    while (std::getline(input, currentLine)) {
        lineIndex++;
        currentLine = trim(currentLine);

        if (currentLine.empty() || currentLine[0] == '#') continue;

        auto splitParts = splitOn(currentLine, "->");
        if (splitParts.size() != 2) {
            throw std::runtime_error(
                "Line " + std::to_string(lineIndex) +
                ": Missing '->' in: " + currentLine
            );
        }

        std::string lhs = trim(splitParts[0]);

        if (lhs.empty()) {
            throw std::runtime_error(
                "Line " + std::to_string(lineIndex) +
                ": Empty left-hand side"
            );
        }

        // ✅ Correct placement: after trim, before further processing
        if (lhs.length() == 1) {
            throw std::runtime_error(
                "Line " + std::to_string(lineIndex) +
                ": Single-character non-terminals are not allowed."
            );
        }

        if (!startAssigned) {
            cfg.setStartSymbol(lhs);
            startAssigned = true;
        }

        auto rhsParts = splitOn(trim(splitParts[1]), "|");

        for (auto& alt : rhsParts) {
            auto symbols = splitWS(trim(alt));

            Production rule;

            for (auto& sym : symbols) {
                if (sym.empty()) continue;

                if (sym == "@" || sym == "epsilon" || sym == "EPSILON")
                    rule.push_back(EPSILON);
                else
                    rule.push_back(sym);
            }

            if (rule.empty())
                rule.push_back(EPSILON);

            cfg.addProduction(lhs, rule);
        }
    }

    if (cfg.isEmpty()) {
        throw std::runtime_error(
            "Grammar file is empty or contains no productions."
        );
    }

    return cfg;
}

std::string GrammarFileParser::trim(const std::string& str) {
    size_t left = str.find_first_not_of(" \t\r\n");
    if (left == std::string::npos) return "";

    size_t right = str.find_last_not_of(" \t\r\n");
    return str.substr(left, right - left + 1);
}

std::vector<std::string> GrammarFileParser::splitOn(const std::string& str,
                                                    const std::string& delimiter) {
    std::vector<std::string> parts;

    size_t start = 0, pos;
    while ((pos = str.find(delimiter, start)) != std::string::npos) {
        parts.push_back(str.substr(start, pos - start));
        start = pos + delimiter.length();
    }

    parts.push_back(str.substr(start));
    return parts;
}

std::vector<std::string> GrammarFileParser::splitWS(const std::string& str) {
    std::vector<std::string> tokens;
    std::istringstream stream(str);

    std::string temp;
    while (stream >> temp)
        tokens.push_back(temp);

    return tokens;
}