# Project 1 – 2D Tower Defense: Requirements Checklist

DMET 502 Computer Graphics, Winter 2026. **Deadline: Monday, November 2nd, 2026 @ 11:59 PM.**
Reference game: Plants vs Zombies. Must use **modern OpenGL (3.3+)**. Graded on mechanics **and** creativity of theme + cutscene.

## Cutscene
- [ ] Fully animated, **10–20 seconds**, plays after "Start" in the main menu, then goes into gameplay
- [ ] At least **one player and one enemy**, visibly animated and interacting
- [ ] Shows **what the players defend and why it matters**
- [ ] Short **dialogue/interaction** between players and enemies (subtitles OK, but not text only)

## Playfield
- [ ] 2D side-view grid, **at least 3 horizontal lanes**
- [ ] **Home base** at the left end, distinct and clearly visible (not just a recolor)
- [ ] Enemies spawn at the **right edge in a random lane**, move left; never switch lanes
- [ ] Players placed on a lane stay on it; all movement stays inside the lane
- [ ] Players (except Defense) walk from the left end to the right; start attacking as soon as placed
- [ ] Enemies start attacking as soon as they appear
- [ ] Player and enemy collide → **both stop** and keep attacking until one dies
- [ ] Attacks can overlap; both keep attacking
- [ ] **No single-primitive objects** – every component needs extra modeling detail (big deduction otherwise)

## Players
| Type | Movement | Attack | Health | Cost |
|------|----------|--------|--------|------|
| Melee | Walks right; jumps/ducks | Close-range weapon **animated in hand** | 5 | Starter, affordable at start |
| Defense | **Stationary** | None – blocks/absorbs attacks | 7 | **3×** melee |
| Long Range | Walks right; jumps/ducks | Projectile that **disappears on hit**; never harms players | 5 | **2×** melee |

- [ ] Distinct visual designs (shape/equipment, **not color only**)
- [ ] Bought with coins; start with enough for **3 Melee**; only Melee unlocked at start
- [ ] Players deal **1 damage per attack** (Defense deals none)
- [ ] Damage shown with **increasing shades of red** (or scale down per hit)
- [ ] Health **always visible** above/below each player (bar, number or primitives)
- [ ] Defeated players are **removed**
- [ ] Players may overlap/pass each other in a lane
- [ ] Players **behind** a Defense player are protected; vulnerable again once past it or if it dies

## Lane selection & controls
- [ ] Hovering highlights the **entire lane**; left click toggles select/deselect; **multiple lanes** can be selected
- [ ] Select a lane, then pick a card → player appears at the **leftmost** position of that lane
- [ ] **W / Up** = all players in selected lanes **jump** (dodges low attacks)
- [ ] **S / Down** = **duck** (dodges high attacks); Defense not affected

## Enemies
| Type | Speed | Attack | Health | Damage |
|------|-------|--------|--------|--------|
| Easy – Upper Ranged | Normal | Ranged, **from above** (duck) | 5 | 1 |
| Medium – Lower Ranged | Normal | Ranged, **from below** (jump) | 5 | 1 |
| Hard – Melee | **Runs** | Close range | 7 | **2** |

- [ ] Distinct designs (not color only), look completely different from players
- [ ] Red damage shading (or scale), health always visible
- [ ] Defeated enemies **drop collectibles**, collected when a player collides with them

## Waves
| Wave | Min enemies | Types |
|------|-------------|-------|
| 1 | 3 | Easy only |
| 2 | 5 | Easy + Medium |
| 3 | 10 | Easy + Medium + Hard |

- [ ] Wave starts when its first enemy appears, ends when its last enemy appears; clear remaining enemies before next wave

## Win / Lose
- [ ] **Win:** all enemies of all 3 waves defeated
- [ ] **Lose:** any enemy reaches the home base → **everything stops**

## Visuals / UI
- [ ] Theme consistent across cutscene, story, environment, characters, weapons
- [ ] **At least 5 environmental elements** that fit the theme, integrated naturally
- [ ] Coin count shown and updated at the **top of the screen**
- [ ] Player cards: locked = **grayscale + no hover/selection**; unlocked = normal colors + hover
- [ ] Cards **auto-unlock** when coins ≥ cost and **auto-lock** again when coins drop below

## Menus
- [ ] **Main menu:** Start (→ cutscene → game), Exit, *(bonus) Sound settings*
- [ ] **Pause menu (Esc):** Continue, Restart, Main Menu
- [ ] **Win/Lose menu:** Restart, Main Menu

## Bonus – Sound (all required for the bonus)
- [ ] Background music
- [ ] Sound effects for **at least 4** interactions (attacks/hits, deaths, lane selection, placement, collecting, win/lose)
- [ ] Sound Settings menu from the Main Menu: volume up, volume down, mute

## Video (2–5 min, with voiceover)
Order: University name & logo → Course name & semester → Project name → Students' names → gameplay (description, aim, how to play) → Thank you.

## Submission
- [ ] **Compiles without errors** (compile error = zero)
- [ ] Only `.h`, `.cpp` files in a `.zip` named **`[Team name]-[Name of one team member].zip`**, uploaded to Drive (grant access), submitted through the form; video as a separate link
