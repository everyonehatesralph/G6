#include "regex_to_nfa.h"
#include <vector>
#include <string>
#include <set>
#include <map>
#include <stack>
#include <queue>
#include <bits/stdc++.h>
using namespace std;

string expandCharClasses(const string &regex)
{
    string out;
    size_t i = 0;
    while (i < regex.size())
    {
        char c = regex[i];
        if (c == '\\')
        {
            if (i + 1 < regex.size())
            {
                out += regex.substr(i, 2);
                i += 2;
            }
            else
                out += regex[i++];
        }
        else if (c == '[')
        {
            size_t j = i + 1;
            while (j < regex.size() && !(regex[j] == ']' && regex[j - 1] != '\\'))
                j++;
            if (j == regex.size())
            {
                out += '[';
                i++;
                continue;
            }

            string content = regex.substr(i + 1, j - (i + 1));
            vector<char> symbols;
            for (size_t k = 0; k < content.size(); k++)
            {
                if (content[k] == '\\' && k + 1 < content.size())
                {
                    symbols.push_back(content[++k]);
                }
                else if (k + 2 < content.size() && content[k + 1] == '-')
                {
                    char a = content[k], b = content[k + 2];
                    if (a <= b)
                        for (char x = a; x <= b; x++)
                            symbols.push_back(x);
                    else
                        for (char x = a; x >= b; x--)
                            symbols.push_back(x);
                    k += 2;
                }
                else
                    symbols.push_back(content[k]);
            }
            out.push_back('(');
            for (size_t k = 0; k < symbols.size(); k++)
            {
                out.push_back(symbols[k]);
                if (k + 1 < symbols.size())
                    out.push_back('|');
            }
            out.push_back(')');
            i = j + 1;
        }
        else
            out += regex[i++];
    }
    return out;
}

vector<string> parseSegments(string a)
{
    int count = 0;
    string temp = "";
    vector<string> seg;
    stack<string> operators;
    string regExp = expandCharClasses(a);

    for (size_t i = 0; i < regExp.length(); i++)
    {
        char c = regExp[i];

        if (c == '(')
        {
            count++;
            if (count == 1)
                continue;
        }
        else if (c == ')')
        {
            count--;
            if (count == 0)
            {
                seg.push_back(temp);
                temp.clear();

                if (i < regExp.length() - 1)
                {
                    char next = regExp[i + 1];
                    if (next != '*' && next != '+' && next != '|' && next != ')')
                        seg.push_back(".");
                }
                continue;
            }
        }

        temp += c;
        if (count == 0)
        {
            seg.push_back(temp);
            temp.clear();

            if (i < regExp.length() - 1)
            {
                char next = regExp[i + 1];
                // If + is Union (like |), then we do NOT insert '.' before it, and not after it.
                // Current char is regExp[i].
                // If regExp[i] is NOT | or + (so it's an operand or * or ) )
                // AND next is NOT * or | or + or ) (so next is an operand or ()
                // Then insert .
                if (regExp[i] != '|' && regExp[i] != '+' && next != '*' && next != '|' && next != '+' && next != ')')
                    seg.push_back(".");
            }
        }
    }
    return seg;
}

NFA createNFA(const string &regex, int &curr)
{
    NFA temp;
    if (regex == "#")
    {
        temp.states.push_back(State());
        return temp;
    }
    else if (regex == "")
    {
        State s;
        s.isFinal = true;
        temp.states.push_back(s);
        temp.alphabet.insert('$');
        return temp;
    }
    else if (regex.length() == 1)
    {
        temp.alphabet.insert(regex[0]);
        temp.states.push_back(State());
        temp.states.push_back(State());

        temp.states[0].transitions[regex[0]].push_back(curr + 1);
        temp.states[1].isFinal = true;

        temp.startState = curr;
        temp.endState = curr + 1;

        curr += 2;
        return temp;
    }
    else if (regex == "." || regex == "|" || regex == "*" || regex == "+")
    {
        return temp;
    }

    vector<string> segments = parseSegments(regex);
    stack<NFA> nfaList;
    stack<string> operatorList;

    for (size_t i = 0; i < segments.size(); i++)
    {
        string seg = segments[i];
        if (seg != "." && seg != "|" && seg != "*")
        {
            // Just treat "+" as a delimiter/operator, don't parse it as an operand
            if (seg == "+") {
                operatorList.push("+");
            } else {
                NFA a = createNFA(seg, curr);
                nfaList.push(a);
            }
        }
        else if (seg == "*")
        {
            NFA process = nfaList.top();
            nfaList.pop();

            process.states[process.states.size() - 1].isFinal = false;
            process.states[process.states.size() - 1].transitions['$'].push_back(process.startState);

            int starti = curr;
            int endi = curr + 1;

            process.states.push_back(State());
            process.states.push_back(State());

            int s = process.states.size();

            process.states.back().isFinal = true;
            process.states[s - 2].transitions['$'].push_back(process.startState); // Body first (matches diagram flow 0->1)
            process.states[s - 2].transitions['$'].push_back(endi); // Exit second (matches diagram flow 0->3)
            process.states[s - 3].transitions['$'].push_back(endi);

            process.startState = starti;
            process.endState = endi;

            curr += 2;

            nfaList.push(process);
        }
        else if (seg == ".")
        {
            operatorList.push(".");
            continue;
        }
        else if (seg == "|")
        {
            operatorList.push("|");
            continue;
        }
        if (!operatorList.empty() && operatorList.top() == ".")
        {
            while (!operatorList.empty() && operatorList.top() == "." && nfaList.size() >= 2)
            {
                if (i + 1 < segments.size() && segments[i + 1] == "*")
                    break;
                // Note: if segments[i+1] is "+", and "+" is union/binary, we DO want to process the dot?
                // Example: a.b+c (a concat b union c).
                // Precedence: * > . > +
                // If top is ".", and next is "+", we should process "." because "." (concat) has higher precedence than "+" (union).
                // So we do NOT break for "+".
                // If next was "*", we break because "*" binds tighter than ".".

                operatorList.pop();

                NFA right = nfaList.top();
                nfaList.pop();
                NFA left = nfaList.top();
                nfaList.pop();

                int leftLast = left.states.size() - 1;
                left.states[leftLast].isFinal = false;
                left.states[leftLast].transitions['$'].push_back(right.startState);

                for (auto &s : right.states)
                {
                    left.states.push_back(s);
                }

                left.endState = right.endState;

                nfaList.push(left);
            }
        }
    }

    while (!operatorList.empty() && nfaList.size() >= 2)
    {
        if (operatorList.top() == "|" || operatorList.top() == "+")
        {
            operatorList.pop();
            NFA right = nfaList.top();
            nfaList.pop();
            NFA left = nfaList.top();
            nfaList.pop();

            left.states[left.states.size() - 1].isFinal = false;
            right.states[right.states.size() - 1].isFinal = false;

            State newstart = State();
            State newend = State();
            newstart.transitions['$'].push_back(left.startState);
            newstart.transitions['$'].push_back(right.startState);
            left.states[left.states.size() - 1].transitions['$'].push_back(curr + 1);
            right.states[right.states.size() - 1].transitions['$'].push_back(curr + 1);
            newend.isFinal = true;

            for (auto &s : right.states)
            {
                left.states.push_back(s);
            }

            left.states.push_back(newstart);
            left.states.push_back(newend);

            left.startState = curr;
            left.endState = curr + 1;

            curr += 2;

            nfaList.push(left);
        }
        else
        {
            operatorList.pop();
        }
    }

    if (nfaList.empty())
        return temp;

    for (char i : regex)
    {
        if (isalnum(i))
        {
            nfaList.top().alphabet.insert(i);
        }
    }

    return nfaList.top();
}

set<int> epsilonClosure(const NFA &nfa, const set<int> &s)
{
    set<int> c = s;
    queue<int> q;
    for (int x : s)
        q.push(x);

    while (!q.empty())
    {
        int u = q.front();
        q.pop();
        if (nfa.states[u].transitions.count('$'))
        {
            for (int v : nfa.states[u].transitions.at('$'))
            {
                if (!c.count(v))
                {
                    c.insert(v);
                    q.push(v);
                }
            }
        }
    }
    return c;
}


string traceTransitions(const NFA &nfa, const string &input, int &i) {
    string output;
    set<pair<int,int>> printedTransitions;
    set<int> currentStates = { nfa.startState };
    queue<int> q;

    for (int s : currentStates) q.push(s);
    set<int> visited;
    while (!q.empty()) {
        int s = q.front(); q.pop();
        if (!visited.insert(s).second) continue;

        if (nfa.states[s].transitions.count('$')) {
            for (int t : nfa.states[s].transitions.at('$')) {
                if (printedTransitions.insert({s,t}).second) {
                    output += "    " + nfa.states[s].symbol + " --epsilon--> " + nfa.states[t].symbol + "\n";
                }
                q.push(t);
                currentStates.insert(t);
            }
        }
    }

    int consumed = 0;

    for (char c : input) {
        set<int> nextStates;

        for (int s : currentStates) {
            if (nfa.states[s].transitions.count(c)) {
                for (int t : nfa.states[s].transitions.at(c)) {
                    if (printedTransitions.insert({s,t}).second) {
                        output += "    " + nfa.states[s].symbol + " --" + c + "--> " + nfa.states[t].symbol + "\n";
                    }
                    nextStates.insert(t);
                }
            }
        }

        if (nextStates.empty()) {
            output += "    No valid transition for '" + string(1, c) + "', stopping.\n";
            break;
        }

        q = queue<int>();
        visited.clear();
        for (int s : nextStates) q.push(s);

        while (!q.empty()) {
            int s = q.front(); q.pop();
            if (!visited.insert(s).second) continue;

            if (nfa.states[s].transitions.count('$')) {
                for (int t : nfa.states[s].transitions.at('$')) {
                    if (printedTransitions.insert({s,t}).second) {
                        output += "    " + nfa.states[s].symbol + " --epsilon--> " + nfa.states[t].symbol + "\n";
                    }
                    q.push(t);
                    nextStates.insert(t);
                }
            }
        }

        currentStates = nextStates;
        consumed++;
    }

    bool accepted = false;
    for (int s : currentStates) {
        if (nfa.states[s].isFinal) {
            accepted = true;
            output += "    " + nfa.states[s].symbol + " --> accepting state\n";
        }
    }

    if (!accepted) output += "    Input rejected.\n";

    i += consumed;
    return output;
}

string findDNAPatterns(const NFA &nfa, const string &dna)
{
    vector<string> results;
    string output = "\nDNA SEARCH\n";
    int i = 0;
    int j;

    for (; i < dna.size(); i++)
    {
        j = i;
        string substring = dna.substr(i);
        string trace = traceTransitions(nfa, substring, i);


        if (trace.find("accepting state") != string::npos)
        {
            results.push_back("Match starting at index " + to_string(j) + " to index " + to_string(i--) + ":\n" + trace);
        }
    }

    for(string s: results){
        output += s + "\n";
    }

    if (!results.empty()) {
        output += "\nFINAL RESULT: ACCEPTED\n";
    } else {
        output += "\nFINAL RESULT: REJECTED\n";
    }

    return output;
}

string testExactMatch(const NFA &nfa, const string &input) {
    int consumed = 0;
    string trace = traceTransitions(nfa, input, consumed);
    
    // Check strict acceptance:
    // 1. Must consume the entire string
    // 2. Must end in an accepting state (trace contains "accepting state")
    //    (traceTransitions returns "Input rejected." if not accepted, or "accepting state" if accepted)
    
    bool consumedAll = (consumed == (int)input.length());
    bool acceptedState = (trace.find("accepting state") != string::npos);
    
    if (consumedAll && acceptedState) {
        return trace + "\nFINAL RESULT: ACCEPTED\n";
    } else {
        if (!consumedAll) {
             trace += "\n    (Stopped early at index " + to_string(consumed) + ")\n";
        }
        return trace + "\nFINAL RESULT: REJECTED\n";
    }
}

void writeOutput(const string &text, const string &folder)
{
    filesystem::create_directories(folder);

    string base = folder + "/output";
    string extension = ".txt";
    string filename = base + extension;

    int counter = 1;
    while (filesystem::exists(filename))
    {
        filename = base + to_string(counter) + extension;
        counter++;
    }

    ofstream out(filename);
    out << text;
    out.close();
}

void reorderStates(NFA &nfa)
{
    if (nfa.states.empty()) return;

    // Map from old index to new index (based on "S<id>" symbol)
    // The symbols were assigned by convert() -> dfs() as "S0", "S1", ...
    vector<int> oldToNew(nfa.states.size());
    vector<State> newStates(nfa.states.size());

    // 1. Build the mapping and place states in new positions
    // Initialize oldToNew with identity in case of failure/partial naming
    for(size_t i=0; i<nfa.states.size(); ++i) oldToNew[i] = i;

    for (size_t i = 0; i < nfa.states.size(); i++)
    {
        if (nfa.states[i].symbol.empty() || nfa.states[i].symbol[0] != 'S')
        {
            // Fallback: If any state is not named S#, abort reorder to avoid corruption
            // Or just continue? Better to abort or just return.
            // But let's assume convert() ran and did its job.
            // If not found, we just keep current order for this index? No, collision risk.
            // Let's just return if we find inconsistency to be safe.
            return;
        }

        try {
            int newIndex = stoi(nfa.states[i].symbol.substr(1));
            if (newIndex >= 0 && newIndex < (int)nfa.states.size()) {
                oldToNew[i] = newIndex;
                newStates[newIndex] = nfa.states[i];
            }
        } catch (...) {
            return; 
        }
    }

    // 2. Update transitions in the new states
    // Note: transitions in 'newStates' still point to OLD indices.
    // We need to map them to NEW indices.
    for (size_t i = 0; i < newStates.size(); i++)
    {
        // Traverse map and vector
        for (auto &kv : newStates[i].transitions)
        {
            for (int &target : kv.second)
            {
                target = oldToNew[target];
            }
        }
    }

    // 3. Update start and end states
    if (nfa.startState != -1) nfa.startState = oldToNew[nfa.startState];
    if (nfa.endState != -1) nfa.endState = oldToNew[nfa.endState];

    // 4. commit
    nfa.states = newStates;
}

