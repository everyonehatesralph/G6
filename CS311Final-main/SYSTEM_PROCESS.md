# System Process Explanation

This document explains **how the system works step-by-step** using simple, everyday language. It is designed to help you understand the internal logic behind each feature.

---

## 1. Regex to NFA (The Pattern Matcher)
**File location:** `regex_to_nfa.cpp`

**Goal:** Turn a text pattern (like `a*b`) into a "machine" that can recognize valid inputs.

**The Concept:** Think of this as building a **maze**. The pattern tells us how to build the walls and paths. To "match" a string, "water" flows through the maze. If water reaches the exit, it's a match.

**Step-by-Step Process:**
1.  **Reading the Formula**: The system first reads your regex pattern. It adds "invisible dots" between letters (e.g., `ab` becomes `a.b`) to understand that `a` comes *before* `b`.
2.  **Building Small Blocks**:
    *   For a letter `a`, it builds a tiny path: `(Start) -> a -> (End)`.
3.  **Gluing Blocks Together** (Thompson's Construction):
    *   **Concatenation (`ab`)**: Connect the end of `a`'s path to the start of `b`'s path. (Walk `a`, then walk `b`).
    *   **Union / OR (`a|b`)**: Create a split in the path. You can go left for `a` OR right for `b`.
    *   **Star (`a*`)**: Create a loop. You can go through `a` as many times as you want, or skip it entirely.
4.  **Running the Machine**: When you give it an input string, the system traces the path through states.
    *   **Strict Matching**: If the input finishes *exactly* when the path hits the "Accepting State" (Exit), the result is **ACCEPTED**. Otherwise, it is **REJECTED**.

**Where this happens in the code (key functions & line ranges):**
- **Regex preprocessing**: `expandCharClasses` and `parseSegments` in `regex_to_nfa.cpp` (lines **11–75** and **78–134**) expand character classes like `[A-Z]` and insert implicit concatenation `.` operators between adjacent pieces.
- **NFA construction**: `createNFA` in `regex_to_nfa.cpp` (lines **136–317**) implements Thompson-style construction for literals, concatenation (`.`), union (`|` and `+`), and Kleene star (`*`), building `State` objects and wiring transitions.
- **State naming and grammar/transition output**: `dfs`, `GrammarAndTransition`, and `convert` in `nfa_to_grammar.cpp` (lines **7–15**, **17–71**, **74–81**) walk the NFA, assign names `S0`, `S1`, …, and generate the regular grammar + transition table text.
- **Exact matching trace**: `traceTransitions` and `testExactMatch` in `regex_to_nfa.cpp` (lines **346–425** and **460–480**) simulate the NFA on an input string, log each transition, and decide **ACCEPTED / REJECTED** based on whether a final state is reached after consuming the **entire** input.

---

## 2. Approximate Matching (The Fuzzy Finder)
**File location:** `approx_match.cpp`

**Goal:** Find a hidden pattern inside a long text, even if there are typos or mistakes.

**The Concept:** Imagine walking through the NFA maze, but you have **"Lives"** (Error Tolerance `k`).

**Step-by-Step Process:**
1.  **Try each starting index**: For every position `start` in the text, the system prints `Match at index start:` and begins from the NFA's `startState` with `err = 0`. (This loop is in `traceApproxMatch`.)
2.  **Follow exact or epsilon transitions first**:
    *   If the current input character matches a transition from the current state, it takes that edge, advances the input index, and logs e.g. `S0 --A--> S1`.
    *   Else, if there is an epsilon (`$`) transition, it takes that and logs e.g. `S1 --$--> S2` without consuming input.
3.  **Spend an error when stuck**:
    *   If there is no exact or epsilon transition and `err < kmax`, the system looks at the first non-epsilon outgoing symbol, takes that edge, increments `err`, advances the input index, and logs it as `--?-->` to show an approximate (forced) step.
    *   If `err == kmax` and no move is possible, the attempt for this `start` index stops.
4.  **Verdict**:
    *   If, for any `start`, the final state reached at the end of the loop is an accepting state, the system logs an accepting message for that start and, at the very end, prints `FINAL RESULT: ACCEPTED`.
    *   If no starting position ends in an accepting state, it prints `FINAL RESULT: REJECTED`.

**Where this happens in the code (key functions & line ranges):**
- **Approximate matching loop**: `traceApproxMatch` in `approx_match.cpp` (lines **12–149**) drives the per-start matching loop, manages the `state`, `pos`, and `err` variables, and prints the transitions (`--A-->`, `--$-->`, `--?-->`) and the final ACCEPTED / REJECTED result.
- **NFA structure reused**: The same `State` and `NFA` definitions from `regex_to_nfa.h` / `regex_to_nfa.cpp` (lines **10–21** and **136–317**) are used to walk transitions for approximate matching.

---

## 3. XML Validation (The Stack Checker)
**File location:** `xml_validator.cpp`

**Goal:** Ensure that computer code tags (like `<title>... </title>`) are balanced correctly.

**The Concept:** Think of a **Stack of Plates** in a cafeteria.

**Step-by-Step Process:**
1.  **Tokenize XML into tags**: The raw XML string is first stripped of spaces and newlines, then broken into a list like `["bookstore", "book", "/book", "/bookstore"]` by reading everything between `<` and `>`.
2.  **Read Start Tag (`<A>`)**: When the system sees an opening tag, it writes the name "A" on a plate and places it on top of the stack.
3.  **Read Content**: It ignores regular text inside the tags (only tags affect the stack).
4.  **Read End Tag (`</A>`)**: When it sees a closing tag, it looks at the **top plate** on the stack.
    *   **Match**: If the closing tag matches the top plate (e.g., `</A>` matches `<A>`), the tags cancel out. The system **removes (pops)** the plate.
    *   **Mismatch**: If the closing tag is `</B>` but the top plate is `<A>`, that's an error. The plates are mixed up.
5.  **Final Check**: After reading the whole file, if the stack is **empty** (no plates left), the XML is **Valid**. If plates are left over, something wasn't closed.

**Where this happens in the code (key functions & line ranges):**
- **Tokenization**: `tokenizeXML` in `xml_validator.cpp` (lines **15–35**) strips spaces/newlines and extracts tag names between `<` and `>`.
- **PDA-style validation**: `validateXML` in `xml_validator.cpp` (lines **38–101**) pushes start-tags onto a `stack<string>`, pops on matching end-tags, reports mismatches or unexpected closes, and prints whether the structure is ACCEPTING or REJECTING.
- **Detailed trace for output files / GUI**: `traceXMLValidation` in `xml_validator.cpp` (lines **112–174**) performs the same stack operations but builds a human-readable log string instead of printing directly.

---

## 4. RNA Secondary Structure (The Folding Checker)
**File location:** `rna_validator.cpp`

**Goal:** Check if a generic strand of RNA (`AUGC...`) can fold onto itself properly.

**The Concept:** Think of **Magnets**. Some letters are attracted to others and stick together.

**Step-by-Step Process:**
1.  **The Stack**: We use the same "Stack of Plates" method as XML.
2.  **Reading Bases**: The system reads one letter at a time (A, G, C, or U). The dot `.` is treated specially and is **ignored** (no push or pop).
3.  **Checking Attraction**: It compares the new letter with the one on top of the stack.
    *   **Valid Pairs**:
        *   **A pairs with U**
        *   **G pairs with C**
        *   **G pairs with U** (Wobble pair).
4.  **Action**:
    *   **Fold (Match)**: If the new letter attracts the top letter (e.g., top is 'A', new is 'U'), they "snap" together. The top letter is **removed** from the stack.
    *   **Wait (No Match)**: If they don't attract (e.g., 'A' and 'G'), the new letter is simply placed on top of the stack, waiting for a future match.
5.  **Final Check**: If the stack is empty at the end, perfectly folded. **ACCEPTED**.

**Where this happens in the code (key functions & line ranges):**
- **Base-pair rules**: `isMatchingPair` in `rna_validator.cpp` (lines **6–12**) encodes the allowed RNA base pairs, including the wobble pair `G-U`.
- **Stack-based simulation**: `traceRNAValidation` in `rna_validator.cpp` (lines **15–48**) walks the RNA string, ignores `.`, pushes bases onto the stack when they cannot pair, pops when a valid pair is found, and finally reports ACCEPTED if the stack is empty and REJECTED otherwise.

---

## 5. State Diagram Visualization (The Artist)
**File location:** `diagram_generator.cpp`

**Goal:** Draw the "maze" (NFA) so you can see it with your eyes.

**The Concept:** Converting a **Blueprint** (Math Logic) into a **House** (Visual Picture). The system speaks "Mermaid", a special language that web browsers understand.

**Step-by-Step Process:**
1.  **Reading States:** The system looks at every "room" (State) in the NFA.
2.  **Writing Instructions:** It translates the connections into a text format:
    *   *System thought:* "State 0 connects to State 1 with letter 'a'."
    *   *Output:* `S0 -->|a| S1`
3.  **Styling:**
    *   **Start State:** It marks the entrance (S0) with a special style.
    *   **Final State:** It marks the exit with a double circle.
4.  **HTML Generation:** Finally, it wraps specific instructions in an HTML file (`diagram.html`).
5.  **Viewing:** When you open this file, the web browser reads the "Mermaid" instructions and draws the circles and arrows for you.

**Where this happens in the code (key functions & line ranges):**
- **Assigning state names `S0`, `S1`, …**: `dfs` and `convert` in `nfa_to_grammar.cpp` (lines **7–15** and **74–81**) walk the NFA from the start state and fill in `state.symbol` fields used in the diagram.
- **Reordering states for nicer layout**: `reorderStates` in `regex_to_nfa.cpp` (lines **502–559**) rearranges the internal `states` vector so that indices follow the logical `S0`, `S1`, … order before diagram generation.
- **Mermaid + HTML generation**: `generateMermaidHTML` in `diagram_generator.cpp` (lines **6–65**) emits the `<html>` wrapper plus a `graph LR` Mermaid diagram containing nodes for each state and labeled edges for every transition (including epsilon as `ε`).
- **GUI “Show Diagram” button**: `ShowDiagram` in `automata_gui.cpp` (roughly lines **116–164**) reads the current regex from the GUI, rebuilds the NFA, calls `convert(nfa)` and `reorderStates(nfa)`, generates `diagram.html` via `generateMermaidHTML`, and opens it in your default browser.

---

