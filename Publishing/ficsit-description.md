# Factory Link

A fast remote control for your whole factory. Press **J** and every machine, generator, extractor and container you've built is in one list, grouped by type and recipe, with live numbers. Open any building's window from anywhere, teleport to it, rename it or pause it.

Built to stay smooth on huge saves: on a factory with 13,000+ buildables the list is read in about **1 ms**, and only the rows on screen are ever drawn or updated.

## What it does

- **One list for everything.** Tabs for All, Production, Extraction, Power, Storage, Stations (train, truck and drone stations) and Other (HUB, MAM, AWESOME Shop and Sinks, benches and the like). Machines are grouped by type and recipe ("Constructor – Iron Plate x24"), and each group shows how many are running, idle, paused or without power, plus its total output.
- **Live numbers.**
  - **Production and extraction:** output per minute.
  - **Generators:** MW produced out of their capacity, with "No demand" when the grid takes nothing from them.
  - **Power Storage:** MWh stored, and whether it's charging, discharging, full or empty.
  - **All machines:** productivity and clock speed.
- **See what's in your storage.** Every container shows its items as icons with amounts, and each storage group adds up everything its containers hold. Hover the icons for the full list.
- **Search anything.** Machine names, recipes, your own names, and items stored in containers: type "iron plate" to find every container holding it.
- **Problems only.** Show only buildings that are idle, paused, without power or without a recipe.
- **Per building:**
  - **Open** its window from anywhere.
  - **Go to** teleports you next to it.
  - **Pause or Resume** it.
  - **Rename** it. Names are saved with your game.
- **Pause all** for a whole group at once.
- **Shortcuts** at the top open the HUB, MAM, AWESOME Shop, AWESOME Sink, Space Elevator, Craft Bench and Equipment Workshop from anywhere (the nearest one).
- **Comes back to the list.** Close a building's window and you're back where you were. This can be turned off at the bottom of the panel.

## How to open it

- Press **J**. You can change the key under **Options > Controls > Keybinds > Factory Link**.
- Or type **/fl** (or **/factorylink**) in chat.
- **J** or **Esc** closes it.

## Why it's fast

- Nothing runs while the panel is closed except a check for its key.
- Opening it makes one quick pass over your buildings. Your log shows how long it took, and so does the bottom of the panel.
- Only rows you can see exist. Scrolling past 500 containers costs the same as 20.
- Visible rows refresh twice a second, and storage group totals every 2 seconds.

## Notes

- Works with buildings from other mods (Mk++ machines, modded containers and so on), as long as they use the game's own building types.
- Built for multiplayer and Windows dedicated servers: teleporting, pausing and renaming go through the host, and names are shared with everyone. Multiplayer hasn't been tested yet. On a client, a container's contents may only show while someone has that container open, because the game only sends container contents to players looking at them. Linux servers aren't supported yet.
- Tested in single player on a large save (about 1,500 listed buildings, 13,400 buildables).

## Changelog

- **1.0.2:** The buttons in the Open row show the icon of their building. Fixed icons of the HUB's built-in parts possibly going missing after loading another save.
- **1.0.1:** AWESOME Sink shortcut in the Open row; sinks are listed under Other with the HUB, MAM and Shop.
- **1.0.0:** First release.

## License

MIT. See [LICENSE](LICENSE).
