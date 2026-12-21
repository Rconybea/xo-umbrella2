Create a new xo satellite library in this umbrella repo using `xo-cmake/bin/scaffold-subdir`.

## Arguments

`$ARGUMENTS` may contain any combination of:
- A bare short name (e.g. `arena` → creates `xo-arena/`)
- `--mode=headeronly` (default) or `--mode=shared`
- `--with-facet=FACET` (requires `--mode=shared`)

If `$ARGUMENTS` is empty, ask the user for the short name and whether they want
`headeronly`, `shared`, or `shared --with-facet=FACET` before proceeding.

## Steps

1. Parse `$ARGUMENTS` to extract `NAME`, `MODE`, and optionally `FACET`.
   If any required information is missing, ask the user before continuing.

2. Run the scaffold script:
   ```
   bash xo-cmake/bin/scaffold-subdir [--mode=MODE] [--with-facet=FACET] NAME
   ```
   Show the command before running it so the user can see exactly what will execute.

3. After success, remind the user of the one manual step the script cannot do:
   add the new subdirectory to the umbrella `CMakeLists.txt`.

   Show them the exact line to add — find the existing `add_subdirectory(xo-…)` block
   in the top-level `CMakeLists.txt` and suggest where the new entry fits (alphabetical
   order or after related satellites).

4. If the script exits with an error (e.g. file conflicts), show the error output and
   stop — do not attempt to work around it.
