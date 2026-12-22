# Our changes to other projects

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.

| Patch | Applies to | Licence | What it does |
|---|---|---|---|
| `MatrixBrandy.patch` | [Matrix Brandy](https://github.com/stardot/MatrixBrandy) 1.23.6, commit `737d895` | GPL-2.0-or-later | Adds the target `TARGET_TUBE`, removes five variable-length arrays, and makes the most common operations faster on that target |
| `beebium-aes-multiply.patch` | [Beebium](https://github.com/rob-smallshire/beebium) 0.27.0, its copy of [AESulator](https://github.com/acheton1984/AESulator) | GPL-3.0-or-later | Adds the setting `multiply`: the ARM2's `MUL` and `MLA` on the emulated ARM1 |

`make fetch` and `make setup` apply them. `make patch` brings the first up to date from the clone.
