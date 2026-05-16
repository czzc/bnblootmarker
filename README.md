# BNB Loot Marker

A DayZ server-side mod that drops a kill marker on Expansion AI corpses so you can actually find your bodies after a firefight.

If you've ever sniped an AI bot at 400m and then spent 10 minutes wandering the
treeline trying to find the corpse, this is for you.

## What it does

When a player kills an Expansion AI bot, the mod drops a bright orange skull
marker at the kill location, visible both as a 3D world marker (floating where
the body fell) and a 2D marker on the M-key map. The marker is labeled
`<player>'s kill`. It sticks around until:

1. The corpse is looted (first item taken removes the marker), or
2. The corpse despawns (fallback cleanup), or
3. The server restarts (everything goes poof).

AI-vs-AI kills (Expansion's faction war stuff) are ignored — only human kills
get marked.

## Requirements

Hard dependencies, declared in `config.cpp`:

- `DZ_Data` — base game
- `DayZExpansion_Core_Scripts` — Expansion core
- `DayZExpansion_Navigation_Scripts` — the marker system this piggybacks on
- `DayZExpansion_AI_Scripts` — the `eAIBase` class we're modding

If your server isn't running Expansion + Expansion AI, this mod doesn't make
sense and won't load. Soft requirement: Expansion server markers and 3D
markers need to be enabled in your Expansion server settings, and clients need
3D server markers visible in their Expansion client settings or they won't
see them on the map. (...ask me how I know.)

## Installation

This is a `@servermod` — it lives only on the server, clients don't need it.

1. Drop `@BNBLootMarker/` into your `DayZServer/` directory alongside your
   other `@`-prefixed mods.
2. Add `@BNBLootMarker;` to your `-servermod=` launch parameter, **after**
   `@DayZ-Dynamic-AI-Addon` (or whatever's spawning your AI). Load order
   matters — Expansion AI scripts need to be parsed first so `eAIBase` exists.
3. Start your server. Tail the RPT — you should see:
   ```
   ENGINE : FileSystem: Adding package '...BNBLootMarker.pbo' to RV filesystem
   SCRIPT : BNBLootMarker
   ```
   No `Cannot compile` lines anywhere. If you see those, something's wrong.

## Verifying it works

Kill an Expansion AI bot. The RPT should show:

```
[BNBLootMarker] Placed marker <killer>'s kill<UID> for <killer> at <pos>
```

If the AI was holding a weapon when they died, you'll also see:

```
[BNBLootMarker] Found an ignored slot - not removing marker
```

That's the engine dropping the AI's weapon from their `LeftHand` slot as
part of death cleanup. The mod filters those out so the marker doesn't get
killed before you can walk to the body.

When you loot the body, you'll see:

```
[BNBLootMarker] Removed marker <UID> (item looted: <slot>)
```

Open your M-key map (or look around for the 3D Marker) and the marker should be gone.

## Configuration

There isn't a config file. Two things you might want to tweak directly in
`Scripts/4_World/Entities/eAIBase.c`:

- `IGNORED_SLOTS` — the array of slot names that _don't_ count as loot
  events. Currently `["LeftHand", "RightHand"]`. Add more if you find Expansion
  AI configs doing on-death cleanup in other slots.
- The marker color and icon are hardcoded near the top of `EEKilled`. Bright
  orange `Skull 3` by default — change `ARGB(255, 255, 165, 0)` for color
  or the `"Skull 3"` string for a different Expansion icon.

## Known quirks

- The `CreateServerMarker(...)` call in `EEKilled` **must be on a single
  line**. Enforce Script's parser chokes on multi-line function args in this
  context — I've hit this issue twice now. There's a `// NOTE:` comment above
  the call. Don't reformat it. Future-you will thank present-you.
- 3D server marker visibility is a client setting. If the marker isn't
  appearing for you on the map but other players can see it, check your
  in-game Expansion settings — there's a toggle.

## License & contributing

This is a personal mod I wrote for a personal Private DayZ server. The repo
is public because why not, but:

- **No warranty.** It works on my server. If it doesn't work on yours, you
  get to keep all the pieces. PRs welcome if you debug something interesting.
- **Credit if you extend.** Fork freely, but please leave attribution to
  cazzac in the source.
- **Consider upstreaming.** If you add a feature that's broadly useful (config
  files, more icons, party visibility filters, kill stats, whatever), open a
  PR back here. I'll probably merge it. I'm pretty chill about it.

## Co-Author

Built with Claude breathing down my neck about git hygiene. 🐻
