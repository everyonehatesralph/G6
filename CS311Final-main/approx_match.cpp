#include <queue>
#include <vector>
#include <tuple>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include "approx_match.h"
#include "regex_to_nfa.h"
using namespace std;


string traceApproxMatch(const NFA &nfa, const string &s, int kmax)
{
    string out = "DNA SEARCH\n\n";
    
    // Validate NFA structure
    if (nfa.startState < 0 || nfa.startState >= (int)nfa.states.size())
    {
        out += "Error: Invalid NFA start state.\n";
        return out;
    }
    
    if (nfa.states.empty())
    {
        out += "Error: NFA has no states.\n";
        return out;
    }
    
    int L = s.size();
    bool anyMatch = false;

    for (int start = 0; start < L; ++start)
    {
        int pos = start;
        int state = nfa.startState;
        int err = 0;
        bool stopped = false;

        out += "Match at index " + to_string(start) + ":\n";

        while (pos <= L && !stopped)
        {
            // Validate state index before accessing
            if (state < 0 || state >= (int)nfa.states.size())
            {
                out += "    Error: Invalid state index " + to_string(state) + ", stopping.\n";
                stopped = true;
                break;
            }
            
            bool moved = false;

            if (pos < L && nfa.states[state].transitions.count(s[pos]))
            {
                const vector<int>& nextStates = nfa.states[state].transitions.at(s[pos]);
                if (nextStates.empty())
                {
                    out += "    Error: Empty transition vector for '" + string(1, s[pos]) + "', stopping.\n";
                    stopped = true;
                    break;
                }
                int nxt = nextStates[0];
                if (nxt < 0 || nxt >= (int)nfa.states.size())
                {
                    out += "    Error: Invalid next state index " + to_string(nxt) + ", stopping.\n";
                    stopped = true;
                    break;
                }
                out += "    " + nfa.states[state].symbol + " --" + s[pos] + "--> " + nfa.states[nxt].symbol + "\n";
                state = nxt;
                pos++;
                moved = true;
                continue;
            }

            if (nfa.states[state].transitions.count('$'))
            {
                const vector<int>& nextStates = nfa.states[state].transitions.at('$');
                if (nextStates.empty())
                {
                    out += "    Error: Empty epsilon transition vector, stopping.\n";
                    stopped = true;
                    break;
                }
                int nxt = nextStates[0];
                if (nxt < 0 || nxt >= (int)nfa.states.size())
                {
                    out += "    Error: Invalid epsilon next state index " + to_string(nxt) + ", stopping.\n";
                    stopped = true;
                    break;
                }
                out += "    " + nfa.states[state].symbol + " --epsilon--> " + nfa.states[nxt].symbol + "\n";
                state = nxt;
                moved = true;
                continue;
            }

            if (err < kmax)
            {
                bool hasForced = false;
                for (auto &kv : nfa.states[state].transitions)
                {
                    char a = kv.first;
                    if (a == '$') continue;

                    const vector<int>& nextStates = kv.second;
                    if (nextStates.empty())
                        continue;
                    
                    int nxt = nextStates[0];
                    if (nxt < 0 || nxt >= (int)nfa.states.size())
                    {
                        out += "    Error: Invalid forced transition next state index " + to_string(nxt) + ", skipping.\n";
                        continue;
                    }
                    out += "    " + nfa.states[state].symbol + " --?--> " + nfa.states[nxt].symbol + "\n";
                    state = nxt;
                    pos++;
                    err++;
                    hasForced = true;
                    moved = true;
                    break;
                }
                if (hasForced) continue;
            }

            if (!moved)
            {
                if (pos < L)
                    out += "    No valid transition for '" + string(1, s[pos]) + "', stopping.\n";
                stopped = true;
            }
        }

        // Validate state index before checking final state
        if (state >= 0 && state < (int)nfa.states.size() && nfa.states[state].isFinal) {
            out += "    " + nfa.states[state].symbol + " --> accepting state\n\n";
            anyMatch = true;
        }
    }

    if (anyMatch) {
         out += "\nFINAL RESULT: ACCEPTED\n";
    } else {
         out += "\nFINAL RESULT: REJECTED\n";
    }

    return out;
}
