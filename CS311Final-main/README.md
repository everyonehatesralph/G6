# Automata Theory Project

This tool demonstrates key concepts of **Automata Theory** through simple, interactive examples. It shows how "machines" (automata) can recognize patterns in text, DNA, and code structure.

## What's Inside?
This application has four main modes:

### 1. Regex to NFA (Exact Matching)
This mode converts a **Regular Expression** (a search pattern) into a machine called an **NFA** (Nondeterministic Finite Automaton).
*   **What it does**: Checks if an input string matches the pattern **exactly**.
*   **New Feature**: Click **"Show Diagram"** to see a visual drawing of the machine (states and arrows).
*   **Example**: `a*` matches "aa", "aaa" (zero or more 'a's).
*   **Supported Operators**:
    *   `*` (Zero or more)
    *   `+` (Union / OR) - *Note: Behaving as 'OR' standard in this tool*
    *   `|` (Union / OR)
    *   Concatenation (e.g. `ab`)
    *   `()` (Grouping)

### 2. Approximate Matching (DNA Search)
This mode searches for a pattern inside a text (like a DNA sequence) but allows for small errors.
*   **What it does**: Finds substrings that "almost" match the pattern.
*   **Error Tolerance (k)**: You can specify how many "mistakes" (insertions, deletions, or substitutions) are allowed.
*   **Output**: explicitly states **ACCEPTED** if a match is found or **REJECTED** if not.

### 3. XML Validation (Pushdown Automaton)
This mode uses a **Pushdown Automaton (PDA)** — a machine with a "stack" memory — to check if XML tags are correctly nested.
*   **What it does**: Ensures every opening tag like `<root>` has a matching closing tag `</root>`.
*   **Example**: `<a><b></b></a>` is Valid. `<a></b>` is Invalid.

### 4. RNA Secondary Structure (Pushdown Automaton)
This mode checks if an RNA sequence can fold onto itself correctly using base pairing.
*   **What it does**: Pairs bases using a stack.
*   **Valid Pairs**:
    *   **A - U** (Adenine - Uracil)
    *   **G - C** (Guanine - Cytosine)
    *   **G - U** (Wobble pair) - *Newly added for 100% accuracy*
*   **Example**: `AGCU` is Valid (A pairs with U, G pairs with C).

---

## How to Run

### GUI Version (Windows)
We recommend using the graphical interface for the best experience.

1.  **Compile**:
    ```bash
    g++ -std=c++17 -municode -mwindows automata_gui.cpp regex_to_nfa.cpp nfa_to_grammar.cpp approx_match.cpp xml_validator.cpp rna_validator.cpp diagram_generator.cpp -o AutomataGUI_FINAL.exe
    ```
2.  **Run**: Double-click `AutomataGUI_FINAL.exe`.

### How to Use the GUI
1.  Select a **Mode** from the dropdown list.
2.  Enter your **Regex** or **Input**.
3.  Click **"Run"**.
4.  Results will appear automatically in the **Output** area at the bottom of the window.
5.  (Optional) Click **"Show Diagram"** to visualize the NFA in your browser.

---

## Technical Features
*   **State Diagrams**: Uses Mermaid.js to generate neat, readable flowcharts of the automata.
*   **Strict Validation**: The logic has been refined to ensure incorrect inputs (like `ab` for `a|b`) are properly rejected.
*   **Space Handling**: Automatically strips spaces from regex inputs to prevent errors.

## Project Structure
*   `automata_gui.cpp`: The main window and button logic.
*   `regex_to_nfa.cpp`: Core logic for building NFAs.
*   `xml_validator.cpp`: PDA logic for XML validation.
*   `rna_validator.cpp`: PDA logic for RNA secondary structure validation.
*   `diagram_generator.cpp`: Creates the visual diagrams.

---
*Created for CS311 Final Project*
