# Naming Rules

This project uses English names and consistent casing for all identifiers.

## General Rules

- All names must be written in English.
- Variables, functions, and data structures must use `camelCase`.
- Constants must use `SNAKE_CASE`.
- Names should describe the meaning, role, or action clearly.

## Functions

- Function names must start with a verb.
- Function names must describe an action.

Good:

```text
loadPuzzle()
saveGrid()
calculateScore()
```

Bad:

```text
puzzleLoader()
gridSave()
scoreCalculation()
```

## Data Structures

- Data structure names, including structs, enums, unions, classes, and similar types, must use `camelCase`.
- Data structure names must be nouns or group names.
- Data structure names must not include their type as a prefix or suffix.

Good:

```text
gridCell
puzzleState
playerSettings
```

Bad:

```text
gridCellStruct
enumPuzzleState
playerSettingsClass
```

## Variables

- Variable names must use `camelCase`.
- Variable names must describe the value, role, or purpose.
- Variable names must not include their type as a prefix or suffix.

Good:

```text
currentScore
selectedCell
remainingHints
```

Bad:

```text
intCurrentScore
selectedCellObject
remainingHintsNumber
```

## Constants

- Constants must use `SNAKE_CASE`.
- Constants should describe fixed values clearly.

Good:

```text
MAX_GRID_SIZE
DEFAULT_TIMER_SECONDS
EMPTY_CELL_VALUE
```

Bad:

```text
maxGridSize
defaultTimerSeconds
emptyCellValue
```
