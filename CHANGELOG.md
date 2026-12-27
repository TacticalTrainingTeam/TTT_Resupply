# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## Unreleased

### Added

- Empty crates: a resupply point can also offer an empty crate of every category, whatever the loadouts contain. Turned on with the new setting **Offer Empty Crates** on the point, off by default. The Game Master turns it on with **Resupply: Empty crates** in the point's properties. Empty crates use the cooldown, but not the stock
- Crates can be carried or dragged from the interaction menu, and put down there or with Ctrl+X. Crates over 40 kg including contents can only be dragged. Both limits and the position of the crate can be set on `TTT_RSP_CarriableCrateComponent`

### Changed

- ACE Core Dev is now required. The Workshop downloads it automatically
- TTT_PortableResupplyBoxes is no longer needed. The crates use the game's wooden boxes directly, with the same size, capacity and actions as before

### Fixed

- Script errors when the Game Master opened the properties of a resupply point

## 1.0.1 - 2026-12-20

Test release on the Workshop.

### Added

- Records the supplies players carry when they first spawn, in every game mode based on the standard game mode. Late joiners are added, respawns are ignored
- Sorts every item into one of eight categories: Ammunition, Grenades, Launchers, Explosives, Medical A, B and C, and Equipment
- Crates with one squad's worth of a category, eight times the average loadout of the requester's side. The crates use the boxes of TTT_PortableResupplyBoxes, which is a dependency
- Resupply point with one request action per category, for one faction or everyone, with blocked categories, a cooldown of 1 s and an optional stock per category
- Game Master support: resupply points in the asset browser, turning objects into resupply points, restocking
- The recorded supplies are written to the log once per faction
- English and German
