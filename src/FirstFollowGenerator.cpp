#include "FirstFollowGenerator.h"
#include <iostream>
#include <iomanip>
#include <sstream>

FirstFollowGenerator::FirstFollowGenerator(const Grammar& cfg)
    : grammar(cfg) {

    for (const auto& nt : cfg.ntOrder) {
        firstSets[nt]  = {};
        followSets[nt] = {};
    }

    computeFirstSets();
    computeFollowSets();
}

/*
 * Computes FIRST sets using iterative fixed-point approach.
 */
void FirstFollowGenerator::computeFirstSets() {
    bool updated = true;

    while (updated) {
        updated = false;

        for (const auto& nt : grammar.ntOrder) {
            for (const auto& rule : grammar.getProductions(nt)) {
                auto result = firstOfSequence(rule);
                if (merge(firstSets[nt], result))
                    updated = true;
            }
        }
    }
}

std::set<std::string> FirstFollowGenerator::firstOfSequence(
        const std::vector<std::string>& symbols) const {

    std::set<std::string> result;

    if (symbols.empty()) {
        result.insert(EPSILON);
        return result;
    }

    bool allNullable = true;

    for (const auto& sym : symbols) {
        auto f = firstOfSymbol(sym);

        for (const auto& x : f) {
            if (x != EPSILON)
                result.insert(x);
        }

        if (!f.count(EPSILON)) {
            allNullable = false;
            break;
        }
    }

    if (allNullable)
        result.insert(EPSILON);

    return result;
}

std::set<std::string> FirstFollowGenerator::firstOfSymbol(
        const std::string& symbol) const {

    if (symbol == EPSILON) return {EPSILON};
    if (Grammar::isTerminal(symbol)) return {symbol};

    auto it = firstSets.find(symbol);
    return (it != firstSets.end()) ? it->second : std::set<std::string>{};
}

/*
 * Computes FOLLOW sets using standard propagation rules.
 */
void FirstFollowGenerator::computeFollowSets() {
    followSets[grammar.startSymbol].insert(EOF_SYM);

    bool updated = true;

    while (updated) {
        updated = false;

        for (const auto& A : grammar.ntOrder) {
            for (const auto& rule : grammar.getProductions(A)) {

                for (size_t i = 0; i < rule.size(); i++) {
                    const std::string& B = rule[i];

                    if (!Grammar::isNonTerminal(B)) continue;

                    std::vector<std::string> remainder(
                        rule.begin() + i + 1, rule.end()
                    );

                    auto firstRem = firstOfSequence(remainder);

                    for (const auto& x : firstRem) {
                        if (x != EPSILON &&
                            followSets[B].insert(x).second)
                            updated = true;
                    }

                    if (firstRem.count(EPSILON)) {
                        if (merge(followSets[B], followSets[A]))
                            updated = true;
                    }
                }
            }
        }
    }
}

/*
 * Accessors
 */
const std::set<std::string>& FirstFollowGenerator::getFirst(
        const std::string& nt) const {

    static const std::set<std::string> empty;
    auto it = firstSets.find(nt);
    return (it != firstSets.end()) ? it->second : empty;
}

const std::set<std::string>& FirstFollowGenerator::getFollow(
        const std::string& nt) const {

    static const std::set<std::string> empty;
    auto it = followSets.find(nt);
    return (it != followSets.end()) ? it->second : empty;
}

/*
 * Formatting helper
 */
static std::string formatSet(const std::set<std::string>& s) {
    if (s.empty()) return "{ }";

    std::string out = "{ ";
    bool first = true;

    for (const auto& val : s) {
        if (!first) out += ", ";
        out += val;
        first = false;
    }

    out += " }";
    return out;
}

void FirstFollowGenerator::printSets() const {
    std::cout << "+-----------------+----------------------+-------------------+\n";
    std::cout << "| Non-Terminal    | FIRST                | FOLLOW            |\n";
    std::cout << "+-----------------+----------------------+-------------------+\n";

    for (const auto& nt : grammar.ntOrder) {
        std::string f  = formatSet(firstSets.at(nt));
        std::string fo = formatSet(followSets.at(nt));

        std::cout << "| " << std::left << std::setw(16) << nt
                  << "| " << std::setw(21) << f
                  << "| " << std::setw(18) << fo << "|\n";
    }

    std::cout << "+-----------------+----------------------+-------------------+\n";
}

bool FirstFollowGenerator::merge(std::set<std::string>& dest,
                                 const std::set<std::string>& src) {

    bool changed = false;

    for (const auto& val : src) {
        if (dest.insert(val).second)
            changed = true;
    }

    return changed;
}