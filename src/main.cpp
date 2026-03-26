#include "Grammar.h"
#include "GrammarFileParser.h"
#include "GrammarTransformer.h"
#include "FirstFollowGenerator.h"
#include "ParsingTable.h"
#include "ParseTreeNode.h"
#include "LL1Parser.h"

#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>

// ── File helpers ─────────────────────────────────────────────────────────

static void saveFile(const std::string& path, const std::string& content) {
    std::ofstream f(path);
    if (!f.is_open()) {
        std::cerr << "  WARNING: Could not save '" << path << "'\n";
        return;
    }
    f << content;
    std::cout << "  [Saved -> " << path << "]\n";
}

static std::vector<std::string> readInputFile(const std::string& path) {
    std::vector<std::string> lines;
    std::ifstream f(path);
    if (!f.is_open()) {
        std::cerr << "  Could not read input file: " << path << "\n";
        return lines;
    }
    std::string line;
    while (std::getline(f, line)) {
        // trim
        size_t s = line.find_first_not_of(" \t\r\n");
        if (s == std::string::npos) continue;
        size_t e = line.find_last_not_of(" \t\r\n");
        line = line.substr(s, e - s + 1);
        if (!line.empty() && line[0] != '#') lines.push_back(line);
    }
    return lines;
}

// Builds plain-text FIRST/FOLLOW for the output file
static std::string buildFFText(const FirstFollowGenerator& ff, const Grammar& g) {
    std::ostringstream oss;
    oss << "=== FIRST and FOLLOW Sets ===\n\n";
    oss << std::left << std::setw(20) << "Non-Terminal"
        << std::setw(35) << "FIRST"
        << "FOLLOW\n";
    oss << std::string(90, '-') << "\n";
    for (const auto& nt : g.ntOrder) {
        // FIRST
        std::string fs = "{ ";
        bool first = true;
        for (auto& x : ff.getFirst(nt)) { if (!first) fs += ", "; fs += x; first = false; }
        fs += " }";
        // FOLLOW
        std::string fo = "{ ";
        first = true;
        for (auto& x : ff.getFollow(nt)) { if (!first) fo += ", "; fo += x; first = false; }
        fo += " }";
        oss << std::left << std::setw(20) << nt << std::setw(35) << fs << fo << "\n";
    }
    return oss.str();
}

// Builds plain-text parsing table for the output file
static std::string buildTableText(const ParsingTable& pt, const Grammar& g) {
    std::ostringstream oss;
    oss << "=== LL(1) Parsing Table ===\n\n";
    auto terms = pt.getTableTerminals();
    oss << std::left << std::setw(18) << "Non-Terminal";
    for (auto& t : terms) oss << std::setw(30) << t;
    oss << "\n" << std::string(18 + 30 * terms.size(), '-') << "\n";
    for (const auto& nt : g.ntOrder) {
        oss << std::left << std::setw(18) << nt;
        for (auto& t : terms) {
            const Production* p = pt.lookup(nt, t);
            std::string cell;
            if (p) {
                cell = nt + " -> ";
                for (size_t i = 0; i < p->size(); i++) {
                    if (i) cell += " ";
                    cell += (*p)[i];
                }
            }
            oss << std::setw(30) << cell;
        }
        oss << "\n";
    }
    oss << "\n";
    if (pt.isLL1())
        oss << "Grammar IS LL(1).\n";
    else {
        oss << "Grammar is NOT LL(1). Conflicts:\n";
        for (auto& c : pt.getConflicts()) oss << "  " << c << "\n";
    }
    return oss.str();
}

// Prints a section heading
static void section(const std::string& title) {
    std::cout << "\n+- " << title << " "
              << std::string(std::max(0, 65 - (int)title.size()), '-') << "\n\n";
}

// ── main ──────────────────────────────────────────────────────────────────

int main(int argc, char* argv[]) {
    std::string grammarFile = (argc > 1) ? argv[1] : "input/grammar1.txt";
    std::string inputFile   = (argc > 2) ? argv[2] : "input/input_valid.txt";

    // Create output directory (best-effort on Windows/Linux)
    system("mkdir -p output 2>nul || mkdir output 2>nul || true");

    std::cout << "\n=================================================\n";
    std::cout << "   CS4031 - Compiler Construction | LL(1) Parser\n";
    std::cout << "   C++ Implementation\n";
    std::cout << "=================================================\n";

    // ── Step 1: Read grammar ─────────────────────────────────────────
    section("Step 1: Reading Grammar from '" + grammarFile + "'");
    Grammar original;
    try {
        original = GrammarFileParser::parse(grammarFile);
        std::cout << original.toString();
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << "\n";
        return 1;
    }

    // ── Step 2: Transform ────────────────────────────────────────────
    section("Step 2: Transforming Grammar");
    std::cout << "  Applying Left-Recursion Removal and Left-Factoring...\n\n";
    Grammar transformed = GrammarTransformer::transform(original);
    std::cout << transformed.toString();

    std::string transContent = "=== Original Grammar ===\n\n" + original.toString()
        + "\n=== Transformed Grammar ===\n\n" + transformed.toString();
    saveFile("output/grammar_transformed.txt", transContent);

    // ── Step 3: FIRST / FOLLOW ───────────────────────────────────────
    section("Step 3: Computing FIRST and FOLLOW Sets");
    FirstFollowGenerator ffGen(transformed);
    ffGen.printSets();
    std::cout << "\n";
    saveFile("output/first_follow_sets.txt", buildFFText(ffGen, transformed));

    // ── Step 4: Parsing Table ────────────────────────────────────────
    section("Step 4: Building LL(1) Parsing Table");
    ParsingTable parsingTable(transformed, ffGen);
    parsingTable.printTable();
    saveFile("output/parsing_table.txt", buildTableText(parsingTable, transformed));

    if (!parsingTable.isLL1()) {
        std::cout << "  WARNING: Grammar is not LL(1). "
                     "Parser will use first production on conflict.\n\n";
    }

    // ── Step 5: Parse input strings ──────────────────────────────────
    section("Step 5: Parsing Input Strings from '" + inputFile + "'");
    auto inputStrings = readInputFile(inputFile);

    if (inputStrings.empty()) {
        std::cout << "  No input strings found.\n";
    }

    LL1Parser parser(transformed, parsingTable, ffGen);

    std::ostringstream allTrees;
    allTrees << "=== Parse Trees ===\n";
    allTrees << "Grammar: " << grammarFile << "\n";
    allTrees << "Input:   " << inputFile   << "\n\n";

    int count = 0;
    for (const auto& line : inputStrings) {
        count++;
        std::cout << "\n  -----  Input #" << count << ": \""
                  << line << "\"  ----------------\n\n";

        auto root = parser.parse(line);

        // Save trace
        std::string traceContent = "=== Parsing Trace #" + std::to_string(count)
            + " ===\nInput: \"" + line + "\"\n\n" + parser.getTrace() + "\n"
            + (parser.getErrors() == 0 ? "Result: ACCEPTED\n"
               : "Result: " + std::to_string(parser.getErrors()) + " ERROR(S)\n");
        saveFile("output/parsing_trace" + std::to_string(count) + ".txt", traceContent);

        if (root) {
            std::cout << "\n  Parse Tree:\n";
            std::cout << "  " << std::string(40, '-') << "\n";
            root->print();
            std::cout << "\n";

            allTrees << "--- Input #" << count << ": \"" << line << "\" ---\n";
            allTrees << root->capture() << "\n";
        } else {
            allTrees << "--- Input #" << count << ": \"" << line
                     << "\" --- [REJECTED / ERRORS]\n\n";
        }
    }

    saveFile("output/parse_trees.txt", allTrees.str());

    std::cout << "\n=== Pipeline complete. ===\n\n";
    return 0;
}
