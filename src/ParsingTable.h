#pragma once
#include "Grammar.h"
#include "FirstFollowGenerator.h"
#include <map>
#include <vector>
#include <string>

/*
 * Builds the LL(1) parsing table using FIRST and FOLLOW sets.
 *
 * For each production A -> alpha:
 *  - Add to M[A][a] for all a in FIRST(alpha) except epsilon
 *  - If epsilon is in FIRST(alpha), add to M[A][b] for all b in FOLLOW(A)
 *
 * Multiple entries in a cell indicate conflicts (non-LL(1) grammar).
 */

class ParsingTable {
public:
    ParsingTable(const Grammar& grammar, const FirstFollowGenerator& ffGen);

    const Production* lookup(const std::string& nt,
                             const std::string& terminal) const;

    bool isLL1() const { return conflicts.empty(); }
    const std::vector<std::string>& getConflicts() const { return conflicts; }
    std::vector<std::string> getTableTerminals() const;
    std::vector<std::string> getTerminalsList() const;

    void printTable() const;

private:
    const Grammar& grammar;
    const FirstFollowGenerator& ffGen;

    std::map<std::string,
        std::map<std::string, std::vector<Production>>> table;

    std::vector<std::string> conflicts;

    void buildParsingTable();

    void insertEntry(const std::string& A,
                     const std::string& terminal,
                     const Production& prod);

    static std::string padRight(const std::string& s, int w);
};