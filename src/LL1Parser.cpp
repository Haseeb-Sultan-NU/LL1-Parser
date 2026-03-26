#include "LL1Parser.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <set>

LL1Parser::LL1Parser(const Grammar& g, const ParsingTable& t,
                     const FirstFollowGenerator& ff)
    : grammar(g), table(t), ffGen(ff), errorCount(0) {}

std::shared_ptr<ParseTreeNode> LL1Parser::parse(const std::string& inputLine) {
    trace.str(""); trace.clear();
    errorCount = 0;

    // Tokenise input
    auto tokens = tokenise(inputLine);
    tokens.push_back(EOF_SYM);

    // Symbol stack (top = back)
    std::stack<std::string> symStack;
    symStack.push(EOF_SYM);
    symStack.push(grammar.startSymbol);

    // Parallel node stack
    auto root = std::make_shared<ParseTreeNode>(grammar.startSymbol);
    auto sentinel = std::make_shared<ParseTreeNode>(EOF_SYM);
    std::stack<std::shared_ptr<ParseTreeNode>> nodeStack;
    nodeStack.push(sentinel);
    nodeStack.push(root);

    int ip   = 0;
    int step = 1;

    printHeader();

    while (!symStack.empty()) {
        std::string X = symStack.top();
        std::string a = tokens[ip];

        // Accept
        if (X == EOF_SYM && a == EOF_SYM) {
            printRow(step++, symStack, tokens, ip, "ACCEPT");
            break;
        }

        // Terminal match
        if (Grammar::isTerminal(X) && X == a) {
            printRow(step++, symStack, tokens, ip, "Match '" + a + "'");
            symStack.pop();
            nodeStack.pop();
            ip++;
            continue;
        }

        // Terminal mismatch
        if (Grammar::isTerminal(X)) {
            std::string msg = "ERROR: Expected '" + X + "' but found '" + a
                              + "'. Inserting '" + X + "'.";
            printRow(step++, symStack, tokens, ip, msg);
            errorCount++;
            symStack.pop();
            nodeStack.pop();
            continue;
        }

        // Non-terminal: table lookup
        const Production* prod = table.lookup(X, a);

        if (prod != nullptr) {
            std::string prodStr = X + " -> ";
            for (size_t i = 0; i < prod->size(); i++) {
                if (i) prodStr += " ";
                prodStr += (*prod)[i];
            }
            printRow(step++, symStack, tokens, ip, "Expand  " + prodStr);

            symStack.pop();
            auto parent = nodeStack.top(); nodeStack.pop();

            // Build child nodes and attach
            std::vector<std::shared_ptr<ParseTreeNode>> childNodes;
            for (const auto& sym : *prod) {
                auto child = std::make_shared<ParseTreeNode>(sym);
                parent->addChild(child);
                childNodes.push_back(child);
            }

            // Push in reverse order
            if (!(prod->size() == 1 && (*prod)[0] == EPSILON)) {
                for (int i = (int)childNodes.size() - 1; i >= 0; i--) {
                    symStack.push((*prod)[i]);
                    nodeStack.push(childNodes[i]);
                }
            }

        } else {
            // Panic mode recovery
            auto followX = ffGen.getFollow(X);
            std::set<std::string> syncSet(followX.begin(), followX.end());
            syncSet.insert(EOF_SYM);

            std::string expected = formatExpected(X);
            std::string msg = "ERROR: No rule for [" + X + ", '" + a
                              + "']. " + expected;
            printRow(step++, symStack, tokens, ip, msg);
            errorCount++;

            bool recovered = false;
            while (ip < (int)tokens.size()) {
                if (syncSet.count(tokens[ip])) {
                    symStack.pop();
                    nodeStack.pop();
                    recovered = true;
                    break;
                }
                printRow(step++, symStack, tokens, ip,
                         "  Panic: skipping '" + tokens[ip] + "'");
                ip++;
            }

            if (!recovered) {
                printRow(step++, symStack, tokens, ip, "Unrecoverable. Aborting.");
                break;
            }
        }
    }

    printSep();
    if (errorCount == 0)
        std::cout << "  => String ACCEPTED successfully.\n\n";
    else
        std::cout << "  => Parsing completed with " << errorCount << " error(s).\n\n";

    return (errorCount == 0) ? root : nullptr;
}

// Tokeniser
std::vector<std::string> LL1Parser::tokenise(const std::string& line) const {
    std::vector<std::string> tokens;
    std::istringstream iss(line);
    std::string tok;
    while (iss >> tok)
        if (tok != EOF_SYM) tokens.push_back(tok);
    return tokens;
}

// Trace helpers
void LL1Parser::printHeader() {
    std::string h2 = "Step   | Stack (top->)                       | Input                     | Action";
    std::string sep(h2.size(), '-');
    std::cout << "\n" << sep << "\n" << h2 << "\n" << sep << "\n";
    trace << "\n" << sep << "\n" << h2 << "\n" << sep << "\n";
}

void LL1Parser::printRow(int step,
                          const std::stack<std::string>& symStack,
                          const std::vector<std::string>& tokens,
                          int ip,
                          const std::string& action) {
    std::string stackStr = stackToStr(symStack);
    std::string inputStr = inputToStr(tokens, ip);
    if ((int)stackStr.size() > 35) stackStr = "~" + stackStr.substr(stackStr.size()-34);
    if ((int)inputStr.size() > 25) inputStr = inputStr.substr(0,24) + "~";

    std::ostringstream row;
    row << std::left << std::setw(6) << step
        << " | " << std::setw(35) << stackStr
        << " | " << std::setw(25) << inputStr
        << " | " << action;
    std::cout << row.str() << "\n";
    trace << row.str() << "\n";
}

void LL1Parser::printSep() {
    std::string sep(100, '-');
    std::cout << sep << "\n";
    trace << sep << "\n";
}

std::string LL1Parser::stackToStr(const std::stack<std::string>& s) const {
    std::stack<std::string> tmp = s;
    std::vector<std::string> v;
    while (!tmp.empty()) { v.push_back(tmp.top()); tmp.pop(); }
    std::reverse(v.begin(), v.end());
    std::string out;
    for (auto& x : v) { if (!out.empty()) out += " "; out += x; }
    return out;
}

std::string LL1Parser::inputToStr(const std::vector<std::string>& tokens, int ip) const {
    std::string out;
    for (int i = ip; i < (int)tokens.size(); i++) {
        if (!out.empty()) out += " ";
        out += tokens[i];
    }
    return out;
}

std::string LL1Parser::formatExpected(const std::string& nt) const {
    auto terms = table.getTableTerminals();
    std::string exp = "Expected one of: [";
    bool first = true;
    for (const auto& t : terms) {
        if (table.lookup(nt, t) != nullptr) {
            if (!first) exp += ", ";
            exp += t; first = false;
        }
    }
    exp += "]";
    return exp;
}
