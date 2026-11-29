# The Last Train - Programming Fundamentals Project (Procedural / No Structs)
Group members: Shahmir Ali (26I2536), Safiullah (26I2516)
CS-1002: Programming Fundamentals (AI & DS)

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files.
- `data/`: Building map (`building.txt`) and configuration (`initial-state.txt`).
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Blueprint diagrams (`Project_Diagram.jpg`) and documentation.

## Build Instructions (g++ C++17)
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```
## Verifying deterministic output

Run the same command script twice and compare the results:

```powershell
Get-Content data\test_victory.txt | .\last_train > run1.txt
copy out\game_summary.txt summary1.txt
Get-Content data\test_victory.txt | .\last_train > run2.txt
fc.exe run1.txt run2.txt
fc.exe summary1.txt out\game_summary.txt
```

Both comparisons print `FC: no differences encountered`.

| Test file | Expected result |
|---|---|
| `test_victory.txt` | Victory, score 520, Energy 23, Time 3 |
| `test_defeat.txt` | Defeat (Time ran out), score 180, Energy 46, Time 0 |
| `test_invalid.txt` | Bad input is rejected with no cost and no crash |
| `test_save_part1.txt` then `test_save_part2.txt` | Quit halfway, resume, same final result as `test_victory.txt` |
