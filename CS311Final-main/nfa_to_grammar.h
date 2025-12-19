#ifndef NFA_TO_GRAMMAR_H
#define NFA_TO_GRAMMAR_H
#include <vector>
#include <bits/stdc++.h>
#include "regex_to_nfa.h"
using namespace std;

void writeOutput(const string &text);
void dfs(NFA&,int,vector<bool>&,int&);
string GrammarAndTransition(NFA&);
string convert(NFA&);

#endif
