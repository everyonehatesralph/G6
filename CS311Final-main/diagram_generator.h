#ifndef DIAGRAM_GENERATOR_H
#define DIAGRAM_GENERATOR_H

#include "regex_to_nfa.h"
#include <string>

// Generates an HTML string containing a Mermaid.js diagram of the NFA
// accepted: optional parameter, if true colors final states green, if false colors them red
std::string generateMermaidHTML(const NFA& nfa, bool accepted = true);

#endif
