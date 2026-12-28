# LILY PAD FIRMWARE

## INFO
This repo is seperate from the main one to make it easier for Terra reviewers to see the new firmware, as a result the old QMK firmware is still available on the main [Lily Pad](https://github.com/Alloy-MVP/Lily-pad) repo which has all of the CAD and files for production.

### Week 1:
- Main menu with 6 different options (5 loadouts and 1 to load the game).
- Mini on screen UI of the keys, responsive and flash when pressed
- Load out 1 is the only one that has a loadout setup so that is why it has its key function on the screen, while the others are blank since they are unassigned.
- While in the main menu you can use the arrow keys to move between options, the hovered option has a slightly larger box around it.
- Main menu keymap: (arrow keys: self explanatory, bottom right key: enter/select)
- While a load out is selected and being used, the top right key will always be escape and bring you back to the main menu.
- When GD is selected the game will automatically start and the map will offset itself so the player is always in the center of the screen.
- GD Keymap: (up arrow: jump, right arrow: respawn)
- Respawning resets the player back to start position and sets time warp to 0
- The level consists of 3 objects (platforms: "_", cubes: "#", and spikes: "^") which the player can collide with.
- The collisions for the platforms are still buggy but the cubes and spikes work intentionally by killing the player unless the object is a cube and they land on the top of it.
- Each object is 4x4 pixels, and the player can jump around 2.1-2.2 blocks (~9px).
- The format for each object in the level is (x, y, type (eg "^"), direction eg "up" (for platform its the length since it can only be horizontal).

*Debug features (used for testing):*
- The 0 on the top right is what speed the time warp is at.
- Pressing the bottom right key decreases the time warp, and the key above it increases it.
- Time warp has increments of (Normal (0), 0.25, 0.5, 1.0) where each number is the amount of seconds between each frame, so at normal its 20fps, at 0.25 timwarp its 4fps, at 0.5 its 2fps, and at 1.0 its 1fps.
- The "False" text below is a bool that changes to true when the player dies, its helpful because I can't get the serial monitor working in vscode so its quite hard to tell if the game froze or the player just died.

### Week 2:
(Firstly week 1's circuitpython firmware is available on the releases page)
- 4 Different keymaps:
  - 1: default
  - 2: wasd
  - 3: arrow keys
  - 4: f1,f2,f3,f5
- Keyboard support via USB (behaves like a keyboard when plugged into a PC)
  
*Debug features:*
- FPS Counter (not hooked up because of the load out boxes, but visible in devlogs)

Basically the max fps I could get on that circuitpython firmware was 20fps and looked horrible. So I decided to switch to custom c++ firmware this week as its much more customizable and more lightweight. The tools I used are: u8g2 for graphics, PIO for hardware for i2c, Pico SDK, and TinyUSB for sending keys over USB as a keyboard. Unfortunately getting all of these working together and joined by c++ was very hard and took around 9 hours of development. However when nothing is displayed on the screen the OLED can reach a peak of 73 fps, while with half of the pixels on it drops to around 60 fps but its still a massive improvement over the 20fps with circuitpython.


### Week 3:
Firstly I'm sorry terra reviewers, I thought you couldn't ship after the week ended so I was literally typing 100wpm and submitted it with 20s left so this more in depth explanation will make up for the small shiplog.

**New Features (all of the other features are very similar to the circuitpython version and are therefore not listed):**
- Lots more objects: Mini spikes, speed portals, jump pads, orbs, portals, dash orbs. (these are just visual, no actual gameplay except for platform and normal spikes which have collisions).
- One other thing that's an improvement to the old circuitpython is that multiple keys can be inverted on the display at once instead of just one at a time
- New UI: I moved the on screen layout to the right and put a line down the center to seperate text on the left, no other loadouts except loadout 3 needs the text since loadout 3 is the only one with macros and since you can only fit 2 characters in each key box I can't put very detailed names for the keys which is what the empty space on the left is for.
- New GD level menu, it has the big box in the center with the levels name, and the progress bar at the bottom which has the number as a % and fills the bar itself up to full depending on that %, there are also arrows on each side as indicators which are jut cosmetic, you can use A and D (left and right) to switch between levels. All of the level data is stored in a array that contains the % progress, attempts (future feauture), and amount of objects so that the drawer only loops through the level object list the correct amount of times and doesnt get an out of bounds.

Other than that, I think the new firmware is slightly ahead of where the old circuitpython firmware stopped since it includes all of its features but with improvements and is just better structured.

# Screenshots of the development over time (week 1):
<img width="1095" height="361" alt="IMG_20261210_104415" src="https://github.com/user-attachments/assets/5b56f9b3-3f4b-49a9-97e6-3f2b5d5603b8" />
<img width="1383" height="508" alt="IMG_20261210_141230" src="https://github.com/user-attachments/assets/98b94246-5500-48fd-afea-012e35f9ee3d" />
<img width="748" height="452" alt="IMG_20261210_154045" src="https://github.com/user-attachments/assets/f422cc43-9c6d-487c-9d86-1b2e51cb28f4" />
<img width="4000" height="3000" alt="IMG_20261213_110707" src="https://github.com/user-attachments/assets/905b83d8-815b-42ea-9afd-d75886145d36" />
<img width="4000" height="3000" alt="IMG_20261213_110709" src="https://github.com/user-attachments/assets/4b0f46d2-5d4c-4287-9a8f-e9736b6a4d8e" />
<img width="2907" height="853" alt="IMG_20261214_134901" src="https://github.com/user-attachments/assets/bcbec935-9d7d-446d-8e0d-bab0e665429e" />


