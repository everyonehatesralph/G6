#include "xml_validator.h"
#include <stack>
#include <iostream>
using namespace std;

static string strip(const string &x)
{
    string r;
    for (char c : x)
        if (c != ' ' && c != '\n' && c != '\t')
            r += c;
    return r;
}

vector<string> tokenizeXML(const string &in)
{
    string x = strip(in), cur;
    bool tag = false;
    vector<string> t;
    for (char c : x)
    {
        if (c == '<')
        {
            tag = true;
            cur.clear();
        }
        else if (c == '>')
        {
            tag = false;
            t.push_back(cur);
        }
        else if (tag)
            cur.push_back(c);
    }
    return t;
}

bool validateXML(const string &xml, bool dbg)
{
    vector<string> t = tokenizeXML(xml);
    stack<string> st;

    cout << "\nXML Validation (PDA Simulation)\n";

    for (auto &x : t)
    {
        if (!x.empty() && x[0] == '/')
        {
            string tag = x.substr(1);
            if (dbg)
                cout << "Read end-tag </" << tag << ">\n";
            if (st.empty())
            {
                cout << "Error: unexpected </" << tag << ">\n";
                return false;
            }
            if (st.top() != tag)
            {
                cout << "Error: expected </" << st.top() << "> got </" << tag << ">\n";
                return false;
            }
            st.pop();
            if (dbg)
                cout << "Matched </" << tag << ">\n";
        }
        else
        {
            if (dbg)
                cout << "Read start-tag <" << x << ">\n";
            st.push(x);
        }
        if (dbg)
        {
            cout << "Stack: [ ";
            stack<string> tmp = st;
            vector<string> rev;
            while (!tmp.empty())
            {
                rev.push_back(tmp.top());
                tmp.pop();
            }
            for (auto it = rev.rbegin(); it != rev.rend(); ++it)
                cout << *it << " ";
            cout << "]\n\n";
        }
    }

    if (st.empty())
    {
        cout << "XML structure is ACCEPTING.\n";
        return true;
    }
    cout << "Error: unclosed tags: ";
    while (!st.empty())
    {
        cout << st.top() << " ";
        st.pop();
    }
    cout << "\nXML structure is REJECTING.\n";
    return false;
}

string traceXMLValidation(const string& xml) {
    vector<string> t = tokenizeXML(xml);
    stack<string> st;
    string out = "XML PDA TRACE\n";
    out += "\n";
    
    int stepNum = 0;

    for (auto &x : t)
    {
        out += "Step " + to_string(stepNum) + ":\n";
        
        if (!x.empty() && x[0] == '/')
        {
            string tag = x.substr(1);
            out += "  Input Symbol: </" + tag + ">\n";
            
            if (st.empty())
            {
                out += "  Action: ERROR - Stack is empty\n";
                out += "  Stack State: [ Empty ]\n";
                out += "\n";
                out += "  Error: Unexpected closing tag </" + tag + "> with no matching opening tag\n";
                out += "\n";
                out += "FINAL RESULT: REJECTED\n";
                return out;
            }
            if (st.top() != tag)
            {
                out += "  Action: ERROR - Tag mismatch\n";
                out += "  Stack State: [ ";
                stack<string> tmp = st;
                vector<string> rev;
                while (!tmp.empty())
                {
                    rev.push_back(tmp.top());
                    tmp.pop();
                }
                for (auto it = rev.rbegin(); it != rev.rend(); ++it)
                    out += *it + " ";
                out += "]\n";
                out += "\n";
                out += "  Error: Expected </" + st.top() + "> but found </" + tag + ">\n";
                out += "\n";
                out += "FINAL RESULT: REJECTED\n";
                return out;
            }
            st.pop();
            out += "  Action: </" + tag + "> matches <" + tag + ">\n";
            out += "  Stack Action: Pop <" + tag + ">\n";
        }
        else
        {
            out += "  Input Symbol: <" + x + ">\n";
            st.push(x);
            out += "  Action: Push <" + x + "> onto stack\n";
        }
        
        out += "  Stack State: [ ";
        if (st.empty())
        {
            out += "Empty";
        }
        else
        {
            stack<string> tmp = st;
            vector<string> rev;
            while (!tmp.empty())
            {
                rev.push_back(tmp.top());
                tmp.pop();
            }
            for (auto it = rev.rbegin(); it != rev.rend(); ++it)
                out += *it + " ";
        }
        out += " ]\n";
        out += "\n";
        stepNum++;
    }

    out += "Final Check:\n";
    if (st.empty())
    {
        out += "  Stack is empty\n";
        out += "  All tags matched\n";
        out += "\n";
        out += "FINAL RESULT: ACCEPTED\n";
    }
    else
    {
        out += "  Stack is not empty\n";
        out += "  Unclosed tags remaining: ";
        while (!st.empty())
        {
            out += "<" + st.top() + "> ";
            st.pop();
        }
        out += "\n";
        out += "\n";
        out += "FINAL RESULT: REJECTED\n";
    }
    return out;
}