# 3D Tower Defense - Wireframe Edition

A 3D tower defense game built with HTML5, Three.js, and wireframe graphics featuring multiple tower types, diverse enemies, and upgrades!

## Features

### 🗼 Tower Types
- **Basic Tower** ($50) - Balanced tower with solid range and damage
- **Rapid Tower** ($75) - Fast firing rate but lower damage
- **Sniper Tower** ($100) - Long range, high damage, slow fire rate
- **Splash Tower** ($120) - Hits multiple enemies with splash damage

### 👾 Enemy Types
- **Weak** - Low health, fast, low reward
- **Normal** - Standard enemy
- **Fast** - Quick movement, less health
- **Strong** - High health, medium speed
- **Tank** - Heavily armored, slow, high reward

### ⬆️ Global Upgrades
- **Damage Upgrade** (100g) - Increases all tower damage
- **Fire Speed Upgrade** (100g) - Increases fire rate of all towers
- **Range Upgrade** (100g) - Increases range of all towers

### 🎮 Game Mechanics
- Waves get progressively harder with more diverse enemies
- Enemy health increases each wave
- Towers can be upgraded individually
- Splash towers deal 50% damage to nearby enemies
- Tower types have different visual appearances (wireframe shapes)

## How to Play

1. Open `index.html` in a web browser
2. **Select a tower type** from the buttons
3. **Click on the grid** to place towers
4. **Buy upgrades** to improve all your towers
5. **Start Wave** to begin spawning enemies
6. Defend your base from enemies reaching the end!

## Controls

- **Left Click**: Place selected tower on grid
- **Space Bar**: Start wave
- **Right Mouse Drag**: Rotate camera
- **Mouse Scroll**: Zoom in/out

## Tower Specs

| Tower | Cost | Range | Fire Rate | Damage | Special |
|-------|------|-------|-----------|--------|---------|
| Basic | 50g | 10 | 1s | 10 | - |
| Rapid | 75g | 8 | 0.4s | 5 | Fast shots |
| Sniper | 100g | 20 | 2s | 25 | Long range |
| Splash | 120g | 12 | 1.5s | 15 | AoE damage |

## Enemy Types

| Enemy | Health | Speed | Reward |
|-------|--------|-------|--------|
| Weak | 20 | Fast | 5g |
| Normal | 30 | Normal | 10g |
| Fast | 15 | Very Fast | 15g |
| Strong | 60 | Slow | 25g |
| Tank | 100 | Very Slow | 40g |

## Strategy Tips

- Early waves: Use Basic towers, they're cost-effective
- Fast enemies: Use Rapid towers with high fire rate
- Tank enemies: Use Sniper or Splash towers
- Investment: Global upgrades benefit ALL towers, great value!
- Positioning: Place towers in clusters to cover the entire path

## File Structure

- `index.html` - Main HTML file with UI and styling
- `game.js` - Complete game logic and mechanics
- `README.md` - Documentation and guides

## Requirements

- Modern web browser with WebGL support (Chrome, Firefox, Edge, Safari)
- Three.js library (loaded from CDN)

## Getting Started

1. Create a folder for your game
2. Save all three files in the folder
3. Open `index.html` in your browser
4. Start playing!

## Future Enhancements

- [ ] Tower selling system
- [ ] Path visualization/planning
- [ ] Special tower abilities
- [ ] Leaderboard/high scores
- [ ] Sound effects
- [ ] Different maps/levels
- [ ] Tower upgrade trees
- [ ] Achievements system