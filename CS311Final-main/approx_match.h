#ifndef APPROX_MATCH_H
#define APPROX_MATCH_H

#include <string>
#include "regex_to_nfa.h"


string traceApproxMatch(const NFA &nfa, const string &s, int kmax);

#endif