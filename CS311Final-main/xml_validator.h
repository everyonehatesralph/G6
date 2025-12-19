#ifndef XML_VALIDATOR_H
#define XML_VALIDATOR_H

#include <string>
#include <vector>

using namespace std;

vector<string> tokenizeXML(const string& xml);

bool validateXML(const string& xml, bool debug = true);

string traceXMLValidation(const string& xml);

#endif