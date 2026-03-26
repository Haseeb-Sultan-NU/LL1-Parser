#include "ParsingTable.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>

ParsingTable::ParsingTable(const Grammar& cfg,
                           const FirstFollowGenerator& ff)
    : grammar(cfg), ffGen(ff) {

    for (const auto& nt : cfg.ntOrder)
        table[nt] = {};

    buildParsingTable();
}

void ParsingTable::buildParsingTable() {
    for (const auto& A : grammar.ntOrder) {
        for (const auto& rule : grammar.getProductions(A)) {

            auto firstSet = ffGen.firstOfSequence(rule);

            for (const auto& terminal : firstSet) {
                if (terminal != EPSILON)
                    insertEntry(A, terminal, rule);
            }

            if (firstSet.count(EPSILON)) {
                for (const auto& followSym : ffGen.getFollow(A)) {
                    insertEntry(A, followSym, rule);
                }
            }
        }
    }
}

void ParsingTable::insertEntry(const std::string& A,
                               const std::string& terminal,
                               const Production& rule) {

    auto& cell = table[A][terminal];

    for (const auto& existing : cell)
        if (existing == rule) return;

    if (!cell.empty()) {
        std::string r1, r2;

        for (const auto& s : cell[0]) r1 += s + " ";
        for (const auto& s : rule)    r2 += s + " ";

        conflicts.push_back(
            "CONFLICT at M[" + A + "][" + terminal + "]: '" +
            A + " -> " + r1 + "' vs '" + A + " -> " + r2 + "'"
        );
    }

    cell.push_back(rule);
}

const Production* ParsingTable::lookup(const std::string& nt,
                                       const std::string& terminal) const {

    auto row = table.find(nt);
    if (row == table.end()) return nullptr;

    auto col = row->second.find(terminal);
    if (col == row->second.end() || col->second.empty())
        return nullptr;

    return &col->second[0];
}

std::vector<std::string> ParsingTable::getTerminalsList() const {
    std::vector<std::string> terms = grammar.getTerminals();
    terms.push_back(EOF_SYM);
    return terms;
}

std::string ParsingTable::padRight(const std::string& str, int width) {
    if ((int)str.size() >= width) return str;
    return str + std::string(width - str.size(), ' ');
}

void ParsingTable::printTable() const {
    auto terminals = getTerminalsList();
    const auto& nts = grammar.ntOrder;

    int ntWidth = 4;
    for (const auto& nt : nts)
        ntWidth = std::max(ntWidth, (int)nt.size());

    std::vector<int> colWidths(terminals.size());
    for (size_t i = 0; i < terminals.size(); i++)
        colWidths[i] = (int)terminals[i].size();

    for (const auto& nt : nts) {
        auto row = table.find(nt);
        if (row == table.end()) continue;

        for (size_t i = 0; i < terminals.size(); i++) {
            auto col = row->second.find(terminals[i]);

            if (col != row->second.end() && !col->second.empty()) {
                std::string entry = nt + " -> ";

                for (size_t j = 0; j < col->second[0].size(); j++) {
                    if (j) entry += " ";
                    entry += col->second[0][j];
                }

                colWidths[i] = std::max(colWidths[i], (int)entry.size());
            }
        }
    }

    std::string separator = "+" + std::string(ntWidth + 2, '-');
    for (int w : colWidths)
        separator += "+" + std::string(w + 2, '-');
    separator += "+";

    std::cout << "\n  LL(1) PARSING TABLE\n" << separator << "\n";

    std::cout << "| " << padRight("NT", ntWidth) << " ";
    for (size_t i = 0; i < terminals.size(); i++)
        std::cout << "| " << padRight(terminals[i], colWidths[i]) << " ";
    std::cout << "|\n" << separator << "\n";

    for (const auto& nt : nts) {
        std::cout << "| " << padRight(nt, ntWidth) << " ";

        auto row = table.find(nt);

        for (size_t i = 0; i < terminals.size(); i++) {
            std::string cell;

            if (row != table.end()) {
                auto col = row->second.find(terminals[i]);

                if (col != row->second.end() && !col->second.empty()) {
                    cell = nt + " -> ";

                    for (size_t j = 0; j < col->second[0].size(); j++) {
                        if (j) cell += " ";
                        cell += col->second[0][j];
                    }

                    if (col->second.size() > 1)
                        cell += " [!]";
                }
            }

            std::cout << "| " << padRight(cell, colWidths[i]) << " ";
        }

        std::cout << "|\n";
    }

    std::cout << separator << "\n";

    if (isLL1()) {
        std::cout << "\n  Grammar IS LL(1): no conflicts found.\n\n";
    } else {
        std::cout << "\n  Grammar is NOT LL(1). Conflicts:\n";
        for (const auto& c : conflicts)
            std::cout << "     " << c << "\n";
        std::cout << "\n";
    }
}
std::vector<std::string> ParsingTable::getTableTerminals() const {
    std::vector<std::string> terms = grammar.getTerminals(); // all grammar terminals
    terms.push_back(EOF_SYM); // add EOF symbol
    return terms;
}