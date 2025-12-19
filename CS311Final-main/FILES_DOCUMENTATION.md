# Project Files Documentation

This document provides a comprehensive explanation of all files in the Automata Theory Project (CS311 Final - Group 6).

---

## 📁 Core Automata Implementation Files

### `regex_to_nfa.h` & `regex_to_nfa.cpp`
**Purpose**: Core implementation for converting regular expressions to Non-deterministic Finite Automata (NFA).

**Key Components**:
- **`State` struct**: Represents a single state in the NFA with transitions, final state flag, and symbol name.
- **`NFA` struct**: Contains a vector of states, alphabet set, start state, and end state indices.
- **`createNFA()`**: Main function that parses a regex string and builds an NFA using Thompson's construction algorithm.
- **`expandCharClasses()`**: Expands character classes like `[A-Z]` into alternations `(A|B|C|...|Z)`.
- **`parseSegments()`**: Breaks down the regex into segments (operands and operators) for processing.
- **`epsilonClosure()`**: Computes epsilon closure for a set of states (used in NFA simulation).
- **`traceTransitions()`**: Traces the NFA execution on an input string, showing all transitions.
- **`findDNAPatterns()`**: Searches for pattern matches within a DNA string (substring matching).
- **`testExactMatch()`**: Tests if an input string exactly matches the regex pattern (full string match).
- **`writeOutput()`**: Writes output text to files in specified output directories.
- **`reorderStates()`**: Reorders NFA states to match logical naming (S0, S1, S2...) for cleaner diagrams.

**Supported Regex Operators**:
- `*` (Kleene star - zero or more)
- `+` (Union/OR operator)
- `|` (Union/OR operator)
- `.` (Concatenation - implicit or explicit)
- `()` (Grouping)
- `[]` (Character classes with ranges like `[A-Z]`)

---

### `nfa_to_grammar.h` & `nfa_to_grammar.cpp`
**Purpose**: Converts an NFA into a regular grammar representation and generates transition tables.

**Key Functions**:
- **`dfs()`**: Performs depth-first search to assign symbolic names (S0, S1, S2...) to NFA states.
- **`GrammarAndTransition()`**: Generates both the regular grammar rules and the transition table from the NFA.
- **`convert()`**: Main entry point that names all states via DFS and then generates the grammar/transition output.

**Output Format**:
- Regular grammar rules (e.g., `S0 -> aS1`, `S1 -> $`)
- Transition table showing state transitions
- Alphabet listing

---

## 🔍 Pattern Matching Files

### `approx_match.h` & `approx_match.cpp`
**Purpose**: Implements approximate/fuzzy pattern matching for DNA sequences with error tolerance.

**Key Function**:
- **`traceApproxMatch()`**: Searches for a pattern (represented as an NFA) within a DNA string, allowing up to `k` errors.

**How It Works**:
1. Tries matching from every starting position in the input string.
2. For each position, simulates NFA execution.
3. When no valid transition exists, uses "forced transitions" (substitutions) if error budget `k` allows.
4. Reports all matches found and whether any match was successful.

**Error Types Supported**:
- **Substitution**: Replace an incorrect character with a correct one (costs 1 error).
- The algorithm uses forced transitions (`--?-->`) to represent substitutions.

**Output**: Detailed trace showing transitions, forced moves, and final ACCEPTED/REJECTED status.

---

## ✅ Validation Files

### `xml_validator.h` & `xml_validator.cpp`
**Purpose**: Validates XML structure using a Pushdown Automaton (PDA) with stack-based parsing.

**Key Functions**:
- **`tokenizeXML()`**: Extracts XML tags from input, stripping whitespace and content.
- **`validateXML()`**: Validates XML structure using a stack to match opening/closing tags.
- **`traceXMLValidation()`**: Provides detailed trace output showing stack operations during validation.

**How It Works**:
1. Tokenizes XML to extract tag names.
2. Uses a stack: push on `<tag>`, pop on `</tag>` if matching.
3. Reports errors for mismatched or unclosed tags.
4. XML is valid if stack is empty at the end.

**Output**: Step-by-step trace showing tag reads, stack state, and final ACCEPTED/REJECTED result.

---

### `rna_validator.h` & `rna_validator.cpp`
**Purpose**: Validates RNA secondary structure by checking if bases can pair correctly using a PDA.

**Key Functions**:
- **`isMatchingPair()`**: Checks if two RNA bases form a valid pair (A-U, G-C, G-U wobble pair).
- **`traceRNAValidation()`**: Validates RNA sequence using stack-based pairing simulation.

**Valid Base Pairs**:
- **A ↔ U** (Adenine - Uracil)
- **G ↔ C** (Guanine - Cytosine)
- **G ↔ U** (Wobble pair - allows flexibility)

**How It Works**:
1. Reads RNA sequence character by character.
2. Ignores `.` characters (unpaired positions).
3. If current base pairs with top of stack, pop the stack.
4. Otherwise, push current base onto stack.
5. RNA is valid if stack is empty at the end (all bases paired).

**Output**: Detailed trace showing position-by-position operations, stack pushes/pops, and final ACCEPTED/REJECTED status.

---

## 🖥️ User Interface Files

### `automata_gui.cpp`
**Purpose**: Windows GUI application using Win32 API for the automata tool.

**Features**:
- Modern dark-themed interface
- Mode selection dropdown (Regex, Approximate, XML, RNA)
- Input fields for regex patterns, input strings, and error tolerance (k)
- **Run** button to execute selected mode
- **Show Diagram** button to visualize NFA in browser (Mermaid.js)
- **Output Display Area**: Large read-only text area that displays results directly in the GUI
- Results automatically appear in the output area after clicking Run
- Output area is scrollable and automatically scrolls to top when new results are displayed

**Key Components**:
- **`WndProc()`**: Main window procedure handling all UI events.
- **`RunSelectedMode()`**: Executes the selected automata operation based on mode and displays results in the output area.
- **`ShowDiagram()`**: Generates and opens HTML diagram of the NFA.
- **`OpenFileDialogRead()`**: File picker for loading test files.

**Window Title**: "Automata Group 6 | Final"

**Compilation**: Requires linking with Windows libraries (`-municode -mwindows` flags).

---

### `console_main.cpp`
**Purpose**: Console-based menu-driven interface for the automata tool.

**Features**:
- Text-based menu system
- Four main modes:
  1. Regex to NFA (Exact Matching)
  2. Approximate Matching
  3. XML Validation
  4. RNA Secondary Structure
- File loading from `tests/` directory
- Toggle between manual input and file input

**Key Functions**:
- **`runRegexExact()`**: Handles regex exact matching mode.
- **`runApproximate()`**: Handles approximate matching mode.
- **`runXMLValidation()`**: Handles XML validation mode.
- **`validateRNA()`**: Handles RNA validation mode.
- **`loadfile()`**: Loads test files from `tests/` directory.

**Output**: Results written to `outputs-r/`, `outputs-a/`, `outputs-x/`, `outputs-p/` directories.

---

## 🎨 Visualization Files

### `diagram_generator.h` & `diagram_generator.cpp`
**Purpose**: Generates visual state diagrams of NFAs using Mermaid.js.

**Key Function**:
- **`generateMermaidHTML()`**: Converts an NFA structure into an HTML file with embedded Mermaid.js diagram.

**Output Format**:
- HTML file (`diagram.html`) with:
  - Mermaid.js graph definition
  - Styling for start states (highlighted background)
  - Styling for final states (green border)
  - All transitions labeled (epsilon shown as "ε")

**Visual Features**:
- States shown as double circles
- Arrows labeled with transition symbols
- Dark theme styling
- Automatically opens in default browser

---

## 🐛 Debug & Utility Files

### `debug_nfa.h` & `debug_main.cpp`
**Purpose**: Debugging utilities for inspecting NFA construction and state ordering.

**Key Function**:
- **`debugNFA()`**: Creates an NFA from a regex, names states, reorders them, and prints detailed state information including transitions.

**Usage**: Compile `debug_main.cpp` to create a standalone debug executable for testing NFA construction.

**Output**: Console output showing:
- Original NFA size
- State symbols after naming
- State transitions after reordering

---

### `dfa_minimize.h` & `dfa_minimize.cpp`
**Purpose**: Placeholder/stub for DFA minimization functionality (not currently implemented).

**Status**: Contains only a `dfaState` struct definition. No implementation present.

**Note**: This file is included in the project structure but is not used by the main application.

---

## 📄 Documentation Files

### `README.md`
**Purpose**: User-facing documentation explaining what the project does, how to compile, and how to use it.

**Contents**:
- Project overview
- Feature descriptions for all four modes
- Compilation instructions
- Usage guide for GUI
- Technical features list
- Project structure overview

---

### `SYSTEM_PROCESS.md`
**Purpose**: Detailed technical documentation explaining how each system component works internally.

**Contents**:
- Step-by-step explanations of each mode
- Code references with line numbers
- Conceptual explanations using analogies
- Internal algorithm descriptions

**Sections**:
1. Regex to NFA (Pattern Matcher)
2. Approximate Matching (Fuzzy Finder)
3. XML Validation (Stack Checker)
4. RNA Secondary Structure (Folding Checker)
5. State Diagram Visualization (The Artist)

---

### `FILES_DOCUMENTATION.md` (This File)
**Purpose**: Comprehensive reference documenting every file in the project.

---

## 📂 Directory Structure

### `tests/`
**Purpose**: Contains test input files for different modes.

**Files**:
- **`test1.txt`**: Sample XML file for XML validation testing.
- **`DNA.txt`**: Long DNA sequence for pattern matching tests.
- **`RNA.txt`**: RNA sequence with `.` characters for RNA validation testing.

---

### `outputs-r/`
**Purpose**: Output directory for Regex to NFA (Exact Matching) results.

**Format**: Text files (`output.txt`, `output1.txt`, ...) containing:
- Regular grammar
- Transition table
- Trace of execution
- Final ACCEPTED/REJECTED status

---

### `outputs-a/`
**Purpose**: Output directory for Approximate Matching results.

**Format**: Text files containing:
- NFA grammar/transitions
- Approximate matching traces from each starting position
- Final ACCEPTED/REJECTED status

---

### `outputs-x/`
**Purpose**: Output directory for XML Validation results.

**Format**: Text files containing:
- XML validation trace
- Stack operations
- Final ACCEPTED/REJECTED status

---

### `outputs-p/`
**Purpose**: Output directory for RNA Secondary Structure validation results.

**Format**: Text files containing:
- RNA validation trace
- Stack operations (push/pop)
- Final ACCEPTED/REJECTED status

---

## 🔧 Executable Files

### `AutomataGUI_FINAL.exe`
**Purpose**: Compiled Windows GUI executable.

**Compilation Command**:
```bash
g++ -std=c++17 -municode -mwindows automata_gui.cpp regex_to_nfa.cpp nfa_to_grammar.cpp approx_match.cpp xml_validator.cpp rna_validator.cpp diagram_generator.cpp -o AutomataGUI_FINAL.exe
```

**Note**: This file is generated by compilation. Recompile after code changes.

---

### `DebugNFA.exe`
**Purpose**: Compiled debug executable for NFA inspection.

**Compilation Command**:
```bash
g++ -std=c++17 debug_main.cpp regex_to_nfa.cpp nfa_to_grammar.cpp -o DebugNFA.exe
```

---

## 📊 Generated Files

### `diagram.html`
**Purpose**: Generated HTML file containing Mermaid.js diagram of the NFA.

**Generated By**: `ShowDiagram()` function in `automata_gui.cpp` or manual call to `generateMermaidHTML()`.

**Note**: This file is overwritten each time a diagram is generated.

---

## 🔗 File Dependencies

### Core Dependency Chain:
```
automata_gui.cpp / console_main.cpp
    ├── regex_to_nfa.h/cpp (core NFA logic)
    ├── nfa_to_grammar.h/cpp (grammar conversion)
    ├── approx_match.h/cpp (approximate matching)
    ├── xml_validator.h/cpp (XML validation)
    ├── rna_validator.h/cpp (RNA validation)
    └── diagram_generator.h/cpp (visualization)
```

### Header Dependencies:
- `regex_to_nfa.h` is included by most files (defines `State` and `NFA` structs)
- `nfa_to_grammar.h` includes `regex_to_nfa.h`
- `approx_match.h` includes `regex_to_nfa.h`
- `diagram_generator.h` includes `regex_to_nfa.h`

---

## 📝 Notes

- All output files are automatically numbered to avoid overwriting previous results.
- The GUI automatically strips whitespace from regex inputs to prevent parsing errors.
- The project uses C++17 standard features (filesystem, etc.).
- Windows-specific code (Win32 API) is only in `automata_gui.cpp`.
- Console version (`console_main.cpp`) is cross-platform compatible.

---

*Last Updated: Project documentation for CS311 Final Project - Group 6*

