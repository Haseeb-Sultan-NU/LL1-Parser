#pragma once
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>

/**
 * Grammar.h
 * Stores a Context-Free Grammar as an ordered map of non-terminals
 * to their list of alternatives (each alternative is a vector of symbols).
 *
 * Insertion order is preserved via a vector<string> for non-terminal ordering
 * and a map for the actual productions.
 *
 * Conventions:
 *   - EPSILON  : "epsilon"
 *   - EOF/end  : "$"
 *   - Non-terminals start with an uppercase letter (multi-char allowed)
 *   - Everything else is a terminal
 */

const std::string EPSILON = "epsilon";
const std::string EOF_SYM = "$";

// A single alternative is a list of symbols
using Production  = std::vector<std::string>;
// All alternatives for one non-terminal
using Alternatives = std::vector<Production>;

class Grammar {
public:
    // Ordered list of non-terminals (preserves insertion order)
    std::vector<std::string> ntOrder;
    // Productions map: NT -> list of alternatives
    std::map<std::string, Alternatives> productions;
    std::string startSymbol;

    Grammar() = default;

    // Deep copy constructor
    Grammar(const Grammar& other) {
        ntOrder     = other.ntOrder;
        productions = other.productions;
        startSymbol = other.startSymbol;
    }
    // Copy assignment operator
    Grammar& operator=(const Grammar& other) {
        if (this != &other) { // Prevent self-assignment
            ntOrder = other.ntOrder;
            productions = other.productions;
            startSymbol = other.startSymbol;
        }
        return *this;
    }
    // Set start symbol
    void setStartSymbol(const std::string& sym) { startSymbol = sym; }

    // Add a single alternative for a non-terminal
    void addProduction(const std::string& nt, const Production& prod) {
        if (productions.find(nt) == productions.end()) {
            ntOrder.push_back(nt);
            productions[nt] = Alternatives();
        }
        productions[nt].push_back(prod);
    }

    // Replace ALL alternatives for a non-terminal
    void setProductions(const std::string& nt, const Alternatives& alts) {
        if (productions.find(nt) == productions.end()) {
            ntOrder.push_back(nt);
        }
        productions[nt] = alts;
    }

    // Remove a non-terminal entirely
    void removeNT(const std::string& nt) {
        productions.erase(nt);
        ntOrder.erase(std::remove(ntOrder.begin(), ntOrder.end(), nt), ntOrder.end());
    }

    // Check if NT exists
    bool hasNT(const std::string& nt) const {
        return productions.find(nt) != productions.end();
    }

    // Get alternatives for a NT (returns empty if not found)
    const Alternatives& getProductions(const std::string& nt) const {
        static const Alternatives empty;
        auto it = productions.find(nt);
        return it != productions.end() ? it->second : empty;
    }

    bool isEmpty() const { return ntOrder.empty(); }

    // Collect all terminals used in the grammar
    std::vector<std::string> getTerminals() const {
        std::vector<std::string> terms;
        std::set<std::string> seen;
        for (const auto& nt : ntOrder) {
            for (const auto& alt : productions.at(nt)) {
                for (const auto& sym : alt) {
                    if (sym != EPSILON && isTerminal(sym) && seen.find(sym) == seen.end()) {
                        terms.push_back(sym);
                        seen.insert(sym);
                    }
                }
            }
        }
        return terms;
    }

    // A symbol is a terminal if it does NOT start with an uppercase letter
    static bool isTerminal(const std::string& sym) {
        if (sym.empty()) return true;
        return !std::isupper((unsigned char)sym[0]);
    }

    static bool isNonTerminal(const std::string& sym) {
        return !isTerminal(sym);
    }

    // Pretty print
    std::string toString() const {
        std::string out;
        for (const auto& nt : ntOrder) {
            out += nt + " -> ";
            const auto& alts = productions.at(nt);
            for (size_t i = 0; i < alts.size(); i++) {
                for (size_t j = 0; j < alts[i].size(); j++) {
                    if (j) out += " ";
                    out += alts[i][j];
                }
                if (i + 1 < alts.size()) out += " | ";
            }
            out += "\n";
        }
        return out;
    }
};
