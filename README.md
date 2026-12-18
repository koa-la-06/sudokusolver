# Sudoku Solver

A terminal-based Sudoku Generator and Solver built using **C and ncurses**. The application provides an interactive terminal interface with keyboard and mouse controls, allowing users to play Sudoku puzzles of varying difficulty, request hints, and reveal the complete solution.

## Features

- **Puzzle Generation:** Generates random, valid 9×9 Sudoku puzzles.
- **Three Difficulty Levels:** Choose between Easy, Medium, and Hard.
- **Unique Solutions:** Generated puzzles are checked to ensure they have exactly one valid solution.
- **Interactive Terminal UI:** Built using ncurses for a visually structured terminal experience.
- **Keyboard Navigation:** Navigate between cells using arrow keys.
- **Mouse Support:** Hover over cells or menu options to highlight them and click to select.
- **Number Entry:** Enter numbers from 1 to 9.
- **Clear Entries:** Remove numbers entered into editable cells.
- **Hints:** Reveal the correct value of an empty cell.
- **Show Solution:** Reveal the complete solution to the current puzzle.
- **Input Validation:** Prevents invalid Sudoku entries.
- **Protected Clues:** Original puzzle values cannot be modified.

## Technologies Used

- **C:** Core implementation, puzzle generation, validation, and solving algorithms.
- **ncurses:** Terminal-based graphical interface, keyboard input, mouse interaction, and color support.

## Getting Started

### Prerequisites

You need:
- GCC compiler
- ncurses development library
- A terminal with ncurses and mouse-event support

On Ubuntu or Debian, install the dependencies using:

```bash
sudo apt update
sudo apt install gcc libncurses-dev
```

### Compilation

Clone or download the project and navigate to its directory.

Compile the source code:

```bash
gcc -Wall -Wextra sudoku_ncurses.c -o sudoku -lncurses
```

### Running the Application

```bash
./sudoku
```

## Controls

| Key / Action | Function |
|---|---|
| Arrow Keys | Navigate between cells |
| Mouse Hover | Highlight a cell or menu option |
| Left Mouse Click | Select a cell or menu option |
| 1–9 | Enter a number |
| Backspace / Delete | Clear an editable cell |
| H | Get a hint |
| S | Reveal the complete solution |
| N | Start a new game |
| Q | Quit the game |

## Implementation Details

### 1. Sudoku Generation

The application generates a complete valid Sudoku grid using randomized backtracking. It then removes selected cells to create a puzzle based on the chosen difficulty level.

### 2. Backtracking Algorithm

The solver uses recursive backtracking to fill empty cells.

For every empty cell:
1. Try numbers from 1 to 9.
2. Check whether the number is valid in its row, column, and 3×3 subgrid.
3. If valid, place the number and recursively solve the remaining board.
4. If the current choice leads to an invalid configuration, backtrack and try another number.

### 3. Solution Uniqueness

The puzzle generator counts the number of possible solutions, stopping once it finds more than one. A puzzle is accepted only if it has exactly one solution.

### 4. Interactive Interface

The ncurses interface provides:
- A dynamically highlighted Sudoku grid.
- Different colors for original clues, user-entered values, selected cells, and invalid moves.
- Keyboard and mouse-based navigation.
- Interactive difficulty selection and gameplay.

## Project Structure

```text
Sudoku-Solver/
│
├── sudoku.c    # Main C source code
└── README.md           # Project documentation
```

## Future Improvements

- Sudoku timer and score tracking.
- Undo and redo functionality.
- Puzzle statistics and performance tracking.
- Additional difficulty levels.
- Save and resume previous games.

---

**Built with C and ncurses.**