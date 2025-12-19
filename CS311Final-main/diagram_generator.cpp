#include "diagram_generator.h"
#include <sstream>
#include <set>
#include <queue>

std::string generateMermaidHTML(const NFA& nfa, bool accepted) {
    std::stringstream ss;
    ss << "<!DOCTYPE html>\n";
    ss << "<html>\n<head>\n";
    ss << "  <meta charset=\"utf-8\">\n";
    ss << "  <title>NFA State Diagram</title>\n";
    ss << "  <script src=\"https://cdn.jsdelivr.net/npm/mermaid/dist/mermaid.min.js\"></script>\n";
    ss << "  <script>mermaid.initialize({startOnLoad:true});</script>\n";
    ss << "  <style>\n";
    ss << "    body { font-family: 'Segoe UI', sans-serif; background: #1e1e1e; color: #f0f0f0; padding: 20px; }\n";
    ss << "    .mermaid { background: #1e1e1e; }\n";
    ss << "    h2 { color: #4CAF50; margin-bottom: 10px; }\n";
    ss << "    .result { font-size: 18px; font-weight: bold; margin-top: 15px; padding: 10px; border-radius: 5px; }\n";
    ss << "    .accepted { background-color: #2d5a2d; color: #4CAF50; }\n";
    ss << "    .rejected { background-color: #5a2d2d; color: #f44336; }\n";
    ss << "  </style>\n";
    ss << "</head>\n<body>\n";
    ss << "  <h2>NFA State Diagram</h2>\n";
    ss << "  <div class=\"result " << (accepted ? "accepted" : "rejected") << "\">\n";
    ss << "    Result: " << (accepted ? "ACCEPTED ✓" : "REJECTED ✗") << "\n";
    ss << "  </div>\n";
    ss << "  <div class=\"mermaid\">\n";
    ss << "    graph LR\n";
    
    // BFS to traverse and link states
    // NFA struct has vector<State> states.
    // Each state has a map<char, vector<int>> transitions.
    // We can just iterate linearly since we have all states in vector.
    
    for (size_t i = 0; i < nfa.states.size(); i++) {
        // Node definition: i((Label))
        // If symbol is empty, use S + index
        std::string label = nfa.states[i].symbol;
        if (label.empty()) label = "S" + std::to_string(i);
        
        // Mermaid id can't have spaces or special chars easily, use index `s_i`
        std::string nodeId = "s_" + std::to_string(i);
        
        ss << "    " << nodeId << "((" << label << "))\n";
        
        // Style final states based on acceptance result
        if (nfa.states[i].isFinal) {
            if (accepted) {
                // Green for accepted
                ss << "    style " << nodeId << " fill:#4CAF50,stroke:#2d5a2d,stroke-width:4px,color:#fff\n";
            } else {
                // Red for rejected
                ss << "    style " << nodeId << " fill:#f44336,stroke:#5a2d2d,stroke-width:4px,color:#fff\n";
            }
        }
        // Style start state
        if ((int)i == nfa.startState) {
             ss << "    style " << nodeId << " fill:#2196F3,stroke:#1565C0,stroke-width:3px,color:#fff\n";
        }
        
        // Transitions
        for (auto const& [key, dests] : nfa.states[i].transitions) {
            std::string edgeLabel;
            if (key == '$') edgeLabel = "epsilon";
            else edgeLabel = std::string(1, key);
            
            for (int destIndex : dests) {
                 std::string destId = "s_" + std::to_string(destIndex);
                 ss << "    " << nodeId << " -->|\"" << edgeLabel << "\"| " << destId << "\n";
            }
        }
    }
    
    ss << "  </div>\n";
    ss << "</body>\n</html>\n";
    return ss.str();
}
