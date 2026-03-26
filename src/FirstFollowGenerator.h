#pragma once
#include "Grammar.h"
#include <map>
#include <set>
#include <vector>
#include <string>

/*
 * Computes FIRST and FOLLOW sets for a CFG using iterative fixed-point logic.
 *
 * FIRST:
 *  - Derived from productions by scanning symbols left-to-right
 *  - Propagates epsilon where applicable
 *
 * FOLLOW:
 *  - Start symbol includes end marker ($)
 *  - Uses standard propagation rules across productions
 */

class FirstFollowGenerator {
public:
    explicit FirstFollowGenerator(const Grammar& cfg);

    std::set<std::string> firstOfSymbol(const std::string& symbol) const;
    std::set<std::string> firstOfSequence(const std::vector<std::string>& symbols) const;

    const std::set<std::string>& getFirst(const std::string& nt) const;
    const std::set<std::string>& getFollow(const std::string& nt) const;

    const std::map<std::string, std::set<std::string>>& getAllFirst() const { return firstSets; }
    const std::map<std::string, std::set<std::string>>& getAllFollow() const { return followSets; }

    void printSets() const;

private:
    const Grammar& grammar;

    std::map<std::string, std::set<std::string>> firstSets;
    std::map<std::string, std::set<std::string>> followSets;

    void computeFirstSets();
    void computeFollowSets();

    static bool merge(std::set<std::string>& dest,
                      const std::set<std::string>& src);
};