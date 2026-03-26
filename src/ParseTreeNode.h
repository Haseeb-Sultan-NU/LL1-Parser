#pragma once
#include <string>
#include <vector>
#include <memory>
#include <iostream>
#include <sstream>

/**
 * ParseTreeNode.h
 * A node in the parse tree.
 * Uses shared_ptr children to avoid manual memory management.
 */
class ParseTreeNode {
public:
    std::string label;
    std::vector<std::shared_ptr<ParseTreeNode>> children;

    explicit ParseTreeNode(const std::string& lbl) : label(lbl) {}

    void addChild(std::shared_ptr<ParseTreeNode> child) {
        children.push_back(child);
    }

    bool isLeaf() const { return children.empty(); }

    /** Prints the tree to stdout in indented ASCII-art format. */
    void print() const {
        std::cout << label << "\n";
        printChildren(children, "");
    }

    /** Captures the tree into a string (for file output). */
    std::string capture() const {
        std::ostringstream oss;
        oss << label << "\n";
        captureChildren(children, "", oss);
        return oss.str();
    }

private:
    static void printChildren(
            const std::vector<std::shared_ptr<ParseTreeNode>>& nodes,
            const std::string& indent) {
        for (size_t i = 0; i < nodes.size(); i++) {
            bool last = (i == nodes.size() - 1);
            std::cout << indent << (last ? "+-> " : "+-- ") << nodes[i]->label << "\n";
            if (!nodes[i]->isLeaf())
                printChildren(nodes[i]->children, indent + (last ? "    " : "|   "));
        }
    }

    static void captureChildren(
            const std::vector<std::shared_ptr<ParseTreeNode>>& nodes,
            const std::string& indent, std::ostringstream& oss) {
        for (size_t i = 0; i < nodes.size(); i++) {
            bool last = (i == nodes.size() - 1);
            oss << indent << (last ? "+--> " : "+--- ") << nodes[i]->label << "\n";
            if (!nodes[i]->isLeaf())
                captureChildren(nodes[i]->children, indent + (last ? "     " : "|    "), oss);
        }
    }
};
