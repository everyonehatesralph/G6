#ifndef DFA_MINIMIZE_H
#define DFA_MINIMIZE_H

#include <vector>
#include <set>
#include "regex_to_nfa.h"
using namespace std;


struct dfaState {
    map<char, vector<int>> transitions;
    bool isFinal = false;
    string symbol;
};



#endif