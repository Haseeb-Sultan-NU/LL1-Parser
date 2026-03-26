# CS4031 - Compiler Construction: Assignment 02
## LL(1) Parser Design & Implementation

**Team Members:**
* Haseeb Sultan - 22i_0874
* Bilal Naveed - 22i_0811

**Programming Language:** C++17

---

### **Project Overview**
This project is a complete, stack-based LL(1) predictive parser built from scratch in C++. It features an automated transformation pipeline that processes a Context-Free Grammar (CFG), eliminates direct and indirect left recursion, applies left factoring, computes FIRST/FOLLOW sets, and generates an LL(1) parsing table. 

The parser uses a stack-based algorithm to evaluate input strings, featuring "Panic Mode" error recovery for syntax mismatches and generating visual Parse Trees (ASTs) for accepted strings.

---

### **Compilation Instructions**
This project uses a standard `Makefile` and is designed to be compiled in a Linux/Unix environment (e.g., Ubuntu or WSL) to support the deep template expansions required by the C++ Standard Library.

1. Open your terminal and navigate to the root directory of the project.
2. Run the following command to compile all source files:
   ```bash
   make