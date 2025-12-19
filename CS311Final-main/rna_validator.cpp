#include "rna_validator.h"
#include <stack>
#include <vector>
using namespace std;

bool isMatchingPair(char open, char close) {
    return (open == 'A' && close == 'U') ||
           (open == 'U' && close == 'A') ||
           (open == 'C' && close == 'G') ||
           (open == 'G' && close == 'C') ||
           (open == 'G' && close == 'U') ||
           (open == 'U' && close == 'G');
}

string traceRNAValidation(const string& s) {
    stack<char> st;
    string out = "RNA PDA TRACE\n";
    out += "\n";

    int stepNum = 0;

    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];

        if (c == '.') {
            out += "Step " + to_string(stepNum) + ":\n";
            out += "  Input Symbol: '.'\n";
            out += "  Action: Ignore (unpaired position)\n";
            out += "  Stack State: [ ";
            if (st.empty()) {
                out += "Empty";
            } else {
                stack<char> tmp = st;
                vector<char> rev;
                while (!tmp.empty()) {
                    rev.push_back(tmp.top());
                    tmp.pop();
                }
                for (auto it = rev.rbegin(); it != rev.rend(); ++it)
                    out += string(1, *it) + " ";
            }
            out += " ]\n";
            out += "\n";
            stepNum++;
            continue;
        }

        out += "Step " + to_string(stepNum) + ":\n";
        out += "  Input Symbol: " + string(1, c) + "\n";

        if (!st.empty() && isMatchingPair(st.top(), c)) {
            char top = st.top();
            st.pop();
            out += "  Action: " + string(1, c) + " matches " + string(1, top) + "\n";
            out += "  Stack Action: Pop " + string(1, top) + "\n";
        } else {
            st.push(c);
            out += "  Action: Push " + string(1, c) + " onto stack\n";
        }

        out += "  Stack State: [ ";
        if (st.empty()) {
            out += "Empty";
        } else {
            stack<char> tmp = st;
            vector<char> rev;
            while (!tmp.empty()) {
                rev.push_back(tmp.top());
                tmp.pop();
            }
            for (auto it = rev.rbegin(); it != rev.rend(); ++it)
                out += string(1, *it) + " ";
        }
        out += " ]\n";
        out += "\n";
        
        stepNum++;
    }

    out += "Final Check:\n";
    if (st.empty()) {
        out += "  Stack is empty\n";
        out += "  Input fully processed\n";
        out += "\n";
        out += "FINAL RESULT: ACCEPTED\n";
    } else {
        out += "  Stack is not empty\n";
        out += "  Unpaired bases remaining: ";
        while (!st.empty()) {
            out += string(1, st.top()) + " ";
            st.pop();
        }
        out += "\n";
        out += "\n";
        out += "FINAL RESULT: REJECTED\n";
    }

    return out;
}

