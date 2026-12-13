تمام، شيلت عمود الـ Role وقسم الكلية. دي النسخة المعدلة كاملة:

````markdown
# 🏰 Castle Battle Simulation

A C++ simulation of a castle defending itself against waves of enemies. The castle has **4 towers** (regions A, B, C, D). Enemies arrive over time, walk toward their tower, and attack it, while each tower fires back at the highest-priority enemies in its region.

The project was built for the **Data Structures** course. All data structures (queue, linked list, priority queue) are **implemented from scratch, without the STL**.

---

## 👥 Team

| # | Name |
|---|------|
| 1 | Abdelrhman Mohamed Yousry Hamed |
| 2 | Mostafa Ismail Farid Abdelaziz Elbakry |
| 3 | Somaya Mohammad Ali |
| 4 | Alaa Yasser Elsharqawy |

---

## ✨ Features

- 4 regions (A, B, C, D), each protected by its own tower
- 6 enemy types: **Fighter, Healer, Freezer, Poisoner, Berserker, Leech**
- Two run modes:
  - **Interactive mode**: GUI (CMUgraphics), click to advance each time step
  - **Silent mode**: no GUI, only the output file
- Input file validation (bad header, duplicate IDs, unsorted arrival times, ...)
- Output file with per-enemy statistics (FD, KD, LT) and tower damage
- **Bonus: Tower reconstruction**: a tower below 20% health shares health with healthy towers
- Enemies are **transported** to the next alive region when their tower is destroyed

---

## 🧱 Data Structures Used

| Data structure | Where it is used | Why |
|---|---|---|
| `LinkedQueue<T>` | Inactive enemies (not arrived yet) | FIFO. Enemies are read sorted by arrival time. enqueue/dequeue/peek are O(1) |
| `LinkedList<T>` (one per region) | Active enemies of each region | O(1) insertion at the end, easy removal and traversal |
| `PriorityQueue<T>` (array-based max-heap) | 1) Killed enemies list 2) Tower target selection | O(log n) insert/extract. Ties leave in insertion order (FIFO) |
| `Node<T>` | Base of the queue and the list | Generic singly-linked node |
| Merge Sort | Sorting killed enemies in the output file | O(n log n), sorted by KTS then FD |
| Fixed arrays | GUI drawing array, tower poison slots | Simple, fixed size |

**Killed-enemies priority:** `-(KTS * 100000 + FD)`, so the smallest kill time comes out first, then the smallest first-shot delay.

---

## 📁 Project Structure

```
DSProject_Code/
├── Demo_Main.cpp          # main(): asks for mode + file names, runs the battle
├── Battle.h / .cpp        # Game loop, enemy lists, time-step logic
├── FileManager.h / .cpp   # Reads the input file, writes the output file
├── Defs.h                 # Constants, enums (REGION, enemyType, GameStatus, ...)
├── Castle/
│   ├── Castle.h / .cpp    # Holds the 4 towers
│   └── Tower.h / .cpp     # Firing, priority, freeze, poison, reconstruction
├── Enemies/
│   ├── Enemy.h / .cpp     # Abstract base class
│   └── Fighter, Healer, Freezer, Poisoner, Berserker, Leech
├── Data_structure/
│   └── Node.h, LinkedQueue.h, LinkedList.h, PriorityQueue.h
├── GUI/                   # GUI drawing on top of CMUgraphicsLib
├── CMUgraphicsLib/        # Graphics library
└── test*.txt              # Sample input / output test cases
```

---

## 🎮 Game Rules

### Enemy types

| Type | Code | Behavior |
|---|---|---|
| Fighter | 1 | Damages the tower: `K * Power / Distance` (`K = 0.5` if health < 50%, else `1`) |
| Healer | 2 | Heals a damaged enemy in the same region within distance ≤ 2 by `Power / 2`. Takes half damage from bullets |
| Freezer | 3 | Throws ice at the tower: `Power / Distance`. The tower freezes when accumulated ice ≥ 10% of its initial health |
| Poisoner | 4 | Poison of `(Power / Distance) / 3` per step for 5 steps, stackable, capped at 5% of the tower's initial health per step |
| Berserker | 5 | Damage grows as it loses health: `rage * Power / Distance` (rage from 1 up to 2) |
| Leech | 6 | Damage `Power / Distance`, heals itself by 50% of the real damage it dealt |

### Towers

- Damage to an enemy (bullet): `(1 / Distance) * TP * (1 / K)` (`K = 2` for healers, otherwise `1`)
- Each step a tower attacks up to **N** enemies, chosen by priority:
  `priority = 10 / distance + power + typeWeight - remainingReload`
- Ice shots (freeze an enemy for 3 steps if distance ≤ 10, otherwise 1 step) never exceed 20% of all fires
- A frozen tower cannot fire for one step
- **Reconstruction (bonus):** a tower below 20% health and the healthy towers put their health together and share it equally

### Movement

- Enemies arrive at distance **60** and move 1 meter per step (minimum distance is **2**)
- An enemy below 50% health moves 1 meter every 2 steps
- A frozen enemy cannot move or act
- When a tower is destroyed, its enemies move to the next alive region (A → B → C → D → A)

### Order of one time step

1. Release frozen towers + apply poison
2. Move active enemies
3. Activate newly arrived enemies
4. Transport enemies of destroyed towers
5. Enemies act (attack / freeze / heal / poison)
6. Towers fire
7. Collect killed enemies
8. Tower reconstruction (bonus)

### Game result

- **WIN**: all enemies are killed
- **LOSS**: all towers are destroyed
- **DRAWN**: anything else

---

## 🚀 Build & Run

**Requirements:** Windows + Visual Studio (C++), with the CMUgraphics library included in the project.

1. Open `DSProject_Code/CastleDSProject.sln` in Visual Studio
2. Build and run (`Ctrl + F5`)
3. Choose the mode:
   - `1` → Interactive (GUI, click to go to the next step)
   - `2` → Silent (output file only)
4. Enter the input file name (e.g. `input1.txt`) and the output file name (e.g. `output.txt`)

---

## 📥 Input File Format

```
TH N TP
ID TYPE AT H POW RLD REG
ID TYPE AT H POW RLD REG
...
-1
```

| Field | Meaning |
|---|---|
| `TH` | Initial health of each tower |
| `N` | Max number of enemies a tower attacks per step |
| `TP` | Tower power |
| `ID` | Unique enemy ID |
| `TYPE` | 1 Fighter, 2 Healer, 3 Freezer, 4 Poisoner, 5 Berserker, 6 Leech |
| `AT` | Arrival time step (the file must be sorted by it) |
| `H` | Enemy health |
| `POW` | Enemy power |
| `RLD` | Reload period |
| `REG` | Region: `A`, `B`, `C` or `D` |

**Example:**

```
200 3 14
1 1 1 30 8 3 A
2 3 1 25 15 4 B
3 1 2 40 10 5 C
-1
```

---

## 📤 Output File Format

```
KTS S FD KD LT
<one line per killed enemy, sorted by KTS then FD>
T1_Total_Damage T2_Total_Damage T3_Total_Damage T4_Total_Damage
<damage values>
Game is WIN / LOSS / DRAWN
Total Enemies = ...                (WIN)
or: Number of killed enemies = ... / Number of alive enemies = ...   (LOSS / DRAWN)
Average First-Shot Delay = ...
Average Kill Delay = ...
```

| Term | Meaning |
|---|---|
| KTS | Kill Time Step |
| S | Enemy ID |
| FD | First-shot Delay = first shot time − arrival time |
| KD | Kill Delay = kill time − first shot time |
| LT | Lifetime = FD + KD |

**Example output** (from `test3_moderate_castle_moderate_enemy`):

```
KTS S FD KD LT
32 1 0 31 31
34 2 0 32 32
...
T1_Total_Damage T2_Total_Damage T3_Total_Damage T4_Total_Damage
2.63 21.11 16.52 31.22
Game is WIN
Total Enemies = 16
Average First-Shot Delay = 2.12
Average Kill Delay = 42.88
```

---

## 🧪 Test Cases

| File | Scenario |
|---|---|
| `test1_weak_castle_weak_enemy.txt` | Weak castle vs weak enemies |
| `test2_weak_castle_strong_enemy.txt` | Weak castle vs strong enemies |
| `test3_moderate_castle_moderate_enemy.txt` | Moderate vs moderate |
| `test4_strong_castle_weak_enemy.txt` | Strong castle vs weak enemies |
| `test5_strong_castle_strong_enemy.txt` | Strong vs strong |
| `test6_moderate_castle_strong_enemy_focused_AB.txt` | Enemies focused on regions A and B |

Each test has a matching `_output.txt` file.
````
