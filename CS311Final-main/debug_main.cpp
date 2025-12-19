#include "debug_nfa.h"
#include "regex_to_nfa.h"
#include <iostream>

int main() {
    std::cout << "Debugging a*" << std::endl;
    debugNFA("a*");
    return 0;
}
