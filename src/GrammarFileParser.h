#pragma once
#include "Grammar.h"
#include <string>
#include <stdexcept>

/*
 * Utility class to load a Context-Free Grammar (CFG) from a text file.
 *
 * Expected structure:
 *   NonTerminal -> sym1 sym2 | sym3 | ...
 *
 * Details:
 *  - Each line defines one non-terminal
 *  - Symbols are whitespace-separated
 *  - Alternatives are separated using '|'
 *  - "epsilon" or "@" represents empty production
 *  - Lines starting with '#' are ignored
 *  - First valid LHS is treated as the start symbol
 */

class GrammarFileParser {
public:
    static Grammar parse(const std::string& path);

private:
    static std::vector<std::string> splitOn(const std::string& str,
                                            const std::string& delimiter);

    static std::vector<std::string> splitWS(const std::string& str);

    static std::string trim(const std::string& str);
};