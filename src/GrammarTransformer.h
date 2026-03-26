#pragma once
#include "Grammar.h"

/*
 * Handles transformation of a CFG into a form suitable for LL(1) parsing.
 *
 * Steps applied:
 *  1. Removal of indirect and direct left recursion
 *  2. Repeated left factoring using longest common prefixes
 *
 * The input grammar remains unchanged; transformations are applied on a copy.
 */

class GrammarTransformer {
public:
    static Grammar transform(const Grammar& input);

private:
    // Left recursion removal
    static void removeLeftRecursion(Grammar& cfg);
    static void substitute(Grammar& cfg,
                           const std::string& A,
                           const std::string& B);
    static void eliminateDirect(Grammar& cfg,
                                const std::string& A);

    // Left factoring
    static void applyLeftFactoring(Grammar& cfg);
    static bool factorOne(Grammar& cfg,
                          const std::string& A);

    // Helpers
    static std::vector<std::string> findLCP(const Alternatives& rules);
    static std::vector<std::string> commonPrefix(const Production& a,
                                                 const Production& b);
    static bool hasPrefix(const Production& rule,
                          const std::vector<std::string>& prefix);
    static std::string generateName(const Grammar& cfg,
                                    const std::string& base);
};