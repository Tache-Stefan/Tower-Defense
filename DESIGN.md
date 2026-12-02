# Tower Defense

## 1. Core Gameplay & Loop
* **Main Menu:** Features a **Play** button, a **Live Language Selector**, and a **Benchmark** option.
* **Map:** A single handcrafted map where enemies follow a hardcoded path from spawn to the player's base.
* **Starting State:** The player begins with **20 Base HP** and **150–200 starting gold** on an empty map. Wave 1 remains idle until the player clicks the **"Start Wave"** button.
* **Wave Progression:** Multiple pre-configured waves of increasing difficulty.
* **Win / Loss Conditions:**
  * Enemies reaching the end of the path deal damage to the Base HP based on their enemy type.
  * **Game Over:** Triggered if Base HP drops to `0`.
  * **Victory:** Triggered upon clearing the final wave, displaying a summary screen with a **Restart** button.

---

## 2. Economy
* **Earning Gold:** Players are rewarded with gold immediately upon defeating enemies.
* **Selling Towers:** Built towers can be sold at any time for a **70% refund** of their total invested value.

---

## 3. Grid & Tile System
Tower placement is governed by a 2D grid divided into four distinct tile states:
* **`TILE_PATH`:** The hardcoded route traversed by enemies (unbuildable).
* **`TILE_BUILDABLE`:** Open grass/terrain where players can click to open the build menu and place a tower.
* **`TILE_OCCUPIED`:** A tile containing an active tower; clicking it opens the **Upgrade / Sell** context menu.
* **`TILE_BLOCKED`:** Decorative elements, rocks, or map borders (unbuildable).

---

## 4. Towers
All towers can be **upgraded** to improve their stats (damage, range, fire rate):
* **Basic Tower:** Standard single-target projectile attacks with balanced range and fire rate.
* **Slow Tower:** Emits an area-of-effect aura or pulse that reduces enemy movement speed within its radius.
* **Bomb Tower:** Fires explosive projectiles that deal splash damage to multiple enemies in an area.

---

## 5. Enemy Archetypes
* **Basic Enemy:** Balanced health and movement speed.
* **Fast Enemy:** Low health, high movement speed (rusher/scout archetype).
* **Heavy Enemy:** High health, slow movement speed (tank archetype; deals higher damage to Base HP if leaked).

---

## 6. Items & Power-Ups
* **Freeze Bomb:** Temporarily freezes all enemies within a targeted area for **2–3 seconds**.
* **Overclock:** Doubles the attack speed of a selected tower for **5 seconds**.

---

## 7. Special Mechanics
* **Targeting Priority:** Each tower features a toggle button allowing the player to switch its targeting behavior between **First** (furthest along the path), **Closest** (nearest to the tower), and **Strongest** (highest current HP).
* **Fast Forward:** A game speed toggle allowing players to switch between **1x** and **2x** speed at any time.

---

## 8. Developer & QA Tools
* **In-Game Debug Menu:** A testing overlay accessible during gameplay with controls to add gold, freeze/pause game logic, jump to a specific wave, and manually spawn enemies.
* **Performance Benchmark:** Accessible from the main menu; runs an automated, heavy stress-test scene packed with entities and effects while displaying real-time metrics such as **FPS**, **frame times**, and **memory usage**.
