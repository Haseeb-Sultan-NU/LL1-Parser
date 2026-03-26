#pragma once
#include "Grammar.h"
#include "ParsingTable.h"
#include "FirstFollowGenerator.h"
#include "ParseTreeNode.h"
#include <stack>
#include <vector>
#include <string>
#include <memory>
#include <sstream>

/**
 * LL1Parser.h
 * Stack-based LL(1) predictive parser with panic-mode error recovery.
 */
class LL1Parser {
public:
    LL1Parser(const Grammar& grammar,
              const ParsingTable& table,
              const FirstFollowGenerator& ffGen);

    /**
     * Parses a single input string (tokens separated by spaces).
     * Returns the parse tree root if accepted (no errors), nullptr otherwise.
     * Prints a step-by-step trace to stdout.
     */
    std::shared_ptr<ParseTreeNode> parse(const std::string& inputLine);

    std::string getTrace()  const { return trace.str(); }
    int         getErrors() const { return errorCount; }
    
private:
    const Grammar&              grammar;
    const ParsingTable&         table;
    const FirstFollowGenerator& ffGen;

    std::ostringstream trace;
    int errorCount;

    std::vector<std::string> tokenise(const std::string& line) const;

    void printHeader();
    void printRow(int step,
                  const std::stack<std::string>& symStack,
                  const std::vector<std::string>& tokens,
                  int ip,
                  const std::string& action);
    void printSep();

    std::string stackToStr(const std::stack<std::string>& s) const;
    std::string inputToStr(const std::vector<std::string>& tokens, int ip) const;
    std::string formatExpected(const std::string& nt) const;
};