#include "GrammarTransformer.h"
#include <algorithm>

Grammar GrammarTransformer::transform(const Grammar& input) {
    Grammar cfg(input);
    removeLeftRecursion(cfg);
    applyLeftFactoring(cfg);
    return cfg;
}

/*
 * Removes indirect and direct left recursion using standard algorithm.
 */
void GrammarTransformer::removeLeftRecursion(Grammar& cfg) {
    std::vector<std::string> order = cfg.ntOrder;

    for (size_t i = 0; i < order.size(); i++) {
        const std::string& currentNT = order[i];

        for (size_t j = 0; j < i; j++) {
            substitute(cfg, currentNT, order[j]);
        }

        eliminateDirect(cfg, currentNT);
    }
}

void GrammarTransformer::substitute(Grammar& cfg,
                                   const std::string& A,
                                   const std::string& B) {
    if (!cfg.hasNT(A) || !cfg.hasNT(B)) return;

    const Alternatives aRules = cfg.getProductions(A);
    const Alternatives bRules = cfg.getProductions(B);

    Alternatives updated;

    for (const auto& rule : aRules) {
        if (!rule.empty() && rule[0] == B) {
            Production remainder(rule.begin() + 1, rule.end());

            for (const auto& bAlt : bRules) {
                Production merged;

                if (bAlt.size() == 1 && bAlt[0] == EPSILON) {
                    merged = remainder.empty() ? Production{EPSILON} : remainder;
                } else {
                    merged = bAlt;
                    merged.insert(merged.end(), remainder.begin(), remainder.end());
                }

                updated.push_back(merged);
            }
        } else {
            updated.push_back(rule);
        }
    }

    cfg.setProductions(A, updated);
}

void GrammarTransformer::eliminateDirect(Grammar& cfg,
                                         const std::string& A) {
    const Alternatives rules = cfg.getProductions(A);

    Alternatives recursive, nonRecursive;

    for (const auto& rule : rules) {
        if (!rule.empty() && rule[0] == A)
            recursive.push_back(rule);
        else
            nonRecursive.push_back(rule);
    }

    if (recursive.empty()) return;

    std::string newNT = generateName(cfg, A + "Prime");

    Alternatives updatedA;

    for (const auto& beta : nonRecursive) {
        Production newRule;

        if (beta.size() == 1 && beta[0] == EPSILON) {
            newRule.push_back(newNT);
        } else {
            newRule = beta;
            newRule.push_back(newNT);
        }

        updatedA.push_back(newRule);
    }

    if (updatedA.empty()) {
        updatedA.push_back({newNT});
    }

    cfg.setProductions(A, updatedA);

    Alternatives newPrimeRules;

    for (const auto& rec : recursive) {
        Production alpha(rec.begin() + 1, rec.end());
        alpha.push_back(newNT);
        newPrimeRules.push_back(alpha);
    }

    newPrimeRules.push_back({EPSILON});
    cfg.setProductions(newNT, newPrimeRules);
}

/*
 * Repeatedly applies left factoring until no further changes occur.
 */
void GrammarTransformer::applyLeftFactoring(Grammar& cfg) {
    bool modified = true;

    while (modified) {
        modified = false;

        std::vector<std::string> nts = cfg.ntOrder;

        for (const auto& nt : nts) {
            if (factorOne(cfg, nt))
                modified = true;
        }
    }
}

bool GrammarTransformer::factorOne(Grammar& cfg,
                                   const std::string& A) {
    if (!cfg.hasNT(A)) return false;

    const Alternatives rules = cfg.getProductions(A);
    if (rules.size() < 2) return false;

    auto prefix = findLCP(rules);
    if (prefix.empty()) return false;

    Alternatives matched, others;

    for (const auto& alt : rules) {
        if (hasPrefix(alt, prefix))
            matched.push_back(alt);
        else
            others.push_back(alt);
    }

    if (matched.size() < 2) return false;

    std::string newNT = generateName(cfg, A + "Prime");

    Alternatives suffixRules;

    for (const auto& alt : matched) {
        Production suffix(alt.begin() + prefix.size(), alt.end());
        if (suffix.empty()) suffix.push_back(EPSILON);
        suffixRules.push_back(suffix);
    }

    cfg.setProductions(newNT, suffixRules);

    Alternatives updatedA;

    Production factored = prefix;
    factored.push_back(newNT);
    updatedA.push_back(factored);

    for (const auto& alt : others)
        updatedA.push_back(alt);

    cfg.setProductions(A, updatedA);

    return true;
}

/*
 * Utility helpers
 */

std::vector<std::string> GrammarTransformer::findLCP(
        const Alternatives& rules) {
    std::vector<std::string> best;

    for (size_t i = 0; i < rules.size(); i++) {
        for (size_t j = i + 1; j < rules.size(); j++) {
            auto prefix = commonPrefix(rules[i], rules[j]);
            if (prefix.size() > best.size())
                best = prefix;
        }
    }

    return best;
}

std::vector<std::string> GrammarTransformer::commonPrefix(
        const Production& a,
        const Production& b) {

    std::vector<std::string> result;
    size_t limit = std::min(a.size(), b.size());

    for (size_t i = 0; i < limit && a[i] == b[i]; i++)
        result.push_back(a[i]);

    return result;
}

bool GrammarTransformer::hasPrefix(
        const Production& rule,
        const std::vector<std::string>& prefix) {

    if (rule.size() < prefix.size()) return false;

    for (size_t i = 0; i < prefix.size(); i++) {
        if (rule[i] != prefix[i]) return false;
    }

    return true;
}

std::string GrammarTransformer::generateName(
        const Grammar& cfg,
        const std::string& base) {

    if (!cfg.hasNT(base)) return base;

    int index = 2;
    while (cfg.hasNT(base + std::to_string(index)))
        index++;

    return base + std::to_string(index);
}