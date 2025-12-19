#ifndef DEBUG_NFA_H
#define DEBUG_NFA_H
#include "regex_to_nfa.h"
#include "nfa_to_grammar.h"
#include <iostream>

void debugNFA(const std::string& regex) {
    int curr = 0;
    NFA nfa = createNFA(regex, curr);
    
    std::cout << "Original NFA Size: " << nfa.states.size() << std::endl;
    // convert names the states
    convert(nfa);
    
    // Check names
    for(size_t i=0; i<nfa.states.size(); ++i) {
        std::cout << "State " << i << " Symbol: " << nfa.states[i].symbol << std::endl;
    }
    
    reorderStates(nfa);
    
    std::cout << "--- After Reorder ---" << std::endl;
    for(size_t i=0; i<nfa.states.size(); ++i) {
        std::cout << "State " << i << " (" << nfa.states[i].symbol << "):" << std::endl;
        for(auto const& [key, dests] : nfa.states[i].transitions) {
            std::string k = (key == '$') ? "EPS" : std::string(1, key);
            std::cout << "  -- " << k << " --> ";
            for(int d : dests) std::cout << d << " ";
            std::cout << std::endl;
        }
    }
}
#endif
