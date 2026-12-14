import usb_hid
import keypad
import board
import bitbangio
import adafruit_ssd1306
import time
from adafruit_hid.keyboard import Keyboard
from adafruit_hid.keycode import Keycode

playing: bool = False
mode = "main_menu"
items = 0
loadout = 0


i2c = bitbangio.I2C(scl=board.D6, sda=board.D10, frequency=400000)
display = adafruit_ssd1306.SSD1306_I2C(128, 32, i2c, addr=0x3C)

KEYBOARD = Keyboard(usb_hid.devices)

KEY_MATRIX = keypad.KeyMatrix(
    column_pins=(board.D3, board.D4, board.D5),
    row_pins=(board.D0, board.D1, board.D2),
    columns_to_anodes=True
)


KEYMAP_DEFAULT = [ 
    Keycode.ESCAPE, #5
    Keycode.LEFT_ARROW, #1
    None,
    Keycode.DELETE, #6
    Keycode.UP_ARROW, #2
    None,
    Keycode.ENTER, #7
    Keycode.DOWN_ARROW, #3
    Keycode.RIGHT_ARROW  #4
]

KEYMAP_GD = [ 
    Keycode.ESCAPE, #5
    Keycode.LEFT_ARROW, #1
    None,
    Keycode.DELETE, #6
    Keycode.UP_ARROW, #2
    None,
    Keycode.ENTER, #7
    Keycode.DOWN_ARROW, #3
    Keycode.RIGHT_ARROW  #4
]

KEYMAP_LOADOUT_1 = [ 
    Keycode.ESCAPE, #5
    Keycode.A, #1
    None,
    Keycode.DELETE, #6
    Keycode.W, #2
    None,
    Keycode.ENTER, #7
    Keycode.S, #3
    Keycode.D  #4
]

KEYMAP_LOADOUT_2 = [ 
    Keycode.ESCAPE, #5
    Keycode.LEFT_ARROW, #1
    None,
    Keycode.DELETE, #6
    Keycode.UP_ARROW, #2
    None,
    Keycode.ENTER, #7
    Keycode.DOWN_ARROW, #3
    Keycode.RIGHT_ARROW  #4
]

KEYMAP_LOADOUT_3 = [ 
    Keycode.ESCAPE, #5
    Keycode.THREE, #1
    None,
    Keycode.DELETE, #6
    Keycode.THREE, #2
    None,
    Keycode.ENTER, #7
    Keycode.THREE, #3
    Keycode.THREE  #4
]

KEYMAP_LOADOUT_4 = [ 
    Keycode.ESCAPE, #5
    Keycode.FOUR, #1
    None,
    Keycode.DELETE, #6
    Keycode.FOUR, #2
    None,
    Keycode.ENTER, #7
    Keycode.FOUR, #3
    Keycode.FOUR  #4
]

KEYMAP_LOADOUT_5 = [ 
    Keycode.ESCAPE, #5
    Keycode.FIVE, #1
    None,
    Keycode.DELETE, #6
    Keycode.FIVE, #2
    None,
    Keycode.ENTER, #7
    Keycode.FIVE, #3
    Keycode.FIVE  #4
]



ALL_KEYMAPS = [
    KEYMAP_GD,
    KEYMAP_LOADOUT_1,
    KEYMAP_LOADOUT_2,
    KEYMAP_LOADOUT_3,
    KEYMAP_LOADOUT_4,
    KEYMAP_LOADOUT_5
]

selected_keymap = ALL_KEYMAPS[0]






Options = ["GD", "1", "2", "3", "4", "5"]
Main_Menu_Boxes = [
    (4, 2, 36, 13),
    (46, 2, 36, 13),
    (88, 2, 36, 13),
    (4, 17, 36, 13),
    (46, 17, 36, 13),
    (88, 17, 36, 13)
]

def main_menu():
    x, y, width, height = Main_Menu_Boxes[0]

    display.fill(0)

    items = 0
    for (x, y, width, height) in Main_Menu_Boxes:
        display.rect(x, y, width, height, 1)
        if items == loadout:
            display.rect(x-2, y-2, width+4, height+4, 1)
        display.text(Options[items], x+4, y+3, 1)
        items += 1

    display.show()


def main_menu_nav(direction):
    global loadout

    if direction == "up" and loadout - 3 >= 0:
        loadout -= 3
    elif direction == "left" and loadout - 1 >= 0:
        loadout -= 1
    elif direction == "down" and loadout + 3 <= 5:
        loadout += 3
    elif direction == "right" and loadout + 1 <= 5:
        loadout += 1


def loadouts_screen(event=None):
    if 1 <= loadout <= 5:
        display.fill(0)
        display.rect(0, 0, 128, 32, 1) #border

        if event is not None and event.pressed:
            if event.key_number == 4:
                display.fill_rect(18, 12, 9, 9, 1) #up
            elif event.key_number == 7:
                display.fill_rect(18, 22, 9, 9, 1) #down
            elif event.key_number == 1:
                display.fill_rect(7, 22, 9, 9, 1) #left
            elif event.key_number == 8:
                display.fill_rect(29, 22, 9, 9, 1) #right

            elif event.key_number == 0:
                display.fill_rect(51, 2, 9, 9, 1) #top
            elif event.key_number == 3:
                display.fill_rect(51, 12, 9, 9, 1) #middle
            elif event.key_number == 6:
                display.fill_rect(51, 22, 9, 9, 1) #bottom

        if selected_keymap == KEYMAP_LOADOUT_1:
            display.text("w", 20, 13, 1)
            display.text("s", 20, 23, 1)
            display.text("a", 9, 23, 1)
            display.text("d", 31, 23, 1)
        elif selected_keymap == KEYMAP_LOADOUT_2:
            display.text("^", 20, 15, 1)
            display.text("-", 20, 23, 1)
            display.text("<", 9, 23, 1)
            display.text(">", 31, 23, 1)

        display.rect(18, 12, 9, 9, 1) #up
        display.rect(18, 22, 9, 9, 1) #down
        display.rect(7, 22, 9, 9, 1) #left
        display.rect(29, 22, 9, 9, 1) #right

        display.rect(51, 2, 9, 9, 1) #top
        display.rect(51, 12, 9, 9, 1) #middle
        display.rect(51, 22, 9, 9, 1) #bottom
        display.fill_rect(53, 4, 5, 5, 1)
        display.fill_rect(53, 14, 5, 5, 1)
        display.fill_rect(53, 24, 5, 5, 1)

        display.text("Loadout "+str(loadout), 70, 12, 1)

        display.show()


def GD():
    Level()


Level1 = [
    (0, 80, "_", 500),
    # (5, 27, "#", "up"),
    # (5, 23, "#", "up"),
    # (4, 21, "#", "up"),
    (14, 4, "^", "up"),
    (15, 4, "^", "up"),
    (16, 4, "^", "up"),

    (64, 77, "^", "up"),
    (68, 77, "#", "up"),
    (68, 73, "#", "up"),
    (86, 73, "_", 4),
    (94, 77, "_", 4),
    (98, 77, "_", 4),
    (110, 69, "_", 4),
    (126, 65, "_", 4),
    (134, 57, "^", "down"),
    (134, 69, "_", 4),
    (142, 73, "#", "up"),
    (142, 77, "#", "up"),
    (146, 73, "#", "up"),
    (146, 77, "#", "up"),
    (158, 65, "_", 4),
    (170, 57, "_", 4),
    (182, 49, "_", 4),
    (190, 37, "#", "up"),
    (190, 41, "^", "down"),
    (190, 53, "_", 4),
    (194, 53, "_", 4),
    (198, 49, "^", "up"),
    (198, 53, "_", 4),
    (210, 61, "_", 4),
    (214, 61, "_", 4),
    (226, 37, "#", "up"),
    (226, 41, "^", "down"),
    (226, 53, "_", 4),
    (234, 41, "#", "up"),
    (234, 45, "^", "down"),
    (234, 57, "_", 4),
    (242, 45, "#", "up"),
    (242, 49, "^", "down"),
    (242, 61, "_", 4),
    (250, 49, "#", "up"),
    (250, 53, "^", "down"),
    (250, 65, "#", "up"),
    (250, 69, "#", "up"),
    (250, 73, "#", "up"),
    (250, 77, "#", "up"),
    (254, 65, "#", "up"),
    (254, 69, "#", "up"),
    (254, 73, "#", "up"),
    (254, 77, "#", "up"),
    (290, 69, "#", "up"),
    (290, 73, "#", "up"),
    (290, 77, "#", "up"),
    (294, 69, "#", "up"),
    (294, 73, "#", "up"),
    (294, 77, "#", "up"),
    (302, 57, "#", "up"),
    (302, 61, "^", "down"),
    (302, 73, "_", 4),
    (314, 61, "#", "up"),
    (314, 65, "^", "down"),
    (314, 77, "#", "up"),
    (334, 77, "^", "up"),
    (338, 73, "#", "up"),
    (338, 77, "#", "up"),
    (342, 77, "^", "up"),
    (346, 77, "^", "up"),
    (350, 77, "^", "up"),
    (354, 77, "^", "up"),
    (402, 69, "#", "up"),
    (402, 73, "#", "up"),
    (402, 77, "#", "up")
]

def Level():
    global camera_x, player_y, colliding, dead, on_ground, velocity, frames, camera_y, last_frame_player_y
    colliding = False
    on_ground = False

    # if player_y < 27 or velocity > 0 and player_y == 27:
    #     frames += 1

    display.fill(0)

    for x, y, object, direction in Level1:
        object_x = int(x - camera_x)
        object_y = int(y - camera_y)
        if object == "^":
            if Hitboxes(15, int(player_y), 4, 4, object_x, y, 4, 4):
                dead = True
        elif object == "#":
            if velocity > 0 and 15 < object_x + 4 and 19 > object_x and player_y + 4 >= y and last_frame_player_y + 4 <= y:
                player_y = y - 4
                velocity = 0
                on_ground = True
            elif Hitboxes(15, int(player_y), 4, 4, object_x, y, 4, 4):
                dead = True
        elif object == "_":
            if velocity > 0 and 15 < object_x + direction and 19 > object_x and player_y + 4 >= y and last_frame_player_y + 4 <= y:
                player_y = y - 4
                velocity = 0
                on_ground = True


        if object == "^":
            if direction == "up":
                display.hline(int(object_x), object_y+3, 4, 1)
                display.line(int(object_x), object_y+3, int(object_x)+2, object_y, 1)
                display.line(int(object_x)+2, object_y, int(object_x)+3, object_y+3, 1)
            elif direction == "down":
                display.hline(int(object_x), object_y, 4, 1)
                display.line(int(object_x), object_y, int(object_x)+2, object_y+3, 1)
                display.line(int(object_x)+2, object_y+3, int(object_x)+3, object_y, 1)
            elif direction == "left":
                pass
            elif direction == "right":
                pass
        elif object == "#":
            display.fill_rect(int(object_x), object_y, 4, 4, 1)
        elif object == "_":
            display.hline(int(object_x), object_y, direction, 1)


    camera_y = player_y - 13
    display.rect(15, int(player_y - camera_y), 4, 4, 1) #player
    display.text(str(time_warp), 100, 0, 1)
    display.text(str(dead), 80, 10, 1)
    display.show()

dead = False
game_speed = 1
last_frame_player_y = 0
player_y = 76
camera_x = 0
camera_y = 0
velocity = 0
gravity = 0.9
jump_height = -4.4
on_ground = False
frames = 0

def Player():
    global player_y, velocity, gravity, dead, on_ground, last_frame_player_y

    if dead:
        return

    last_frame_player_y = player_y
    if not on_ground:
        velocity += gravity

    # Freezes the player at max jump height for testing
    # if velocity >= 0 and player_y <= 75:
    #     velocity = 0
    #     return

    player_y += velocity

    if player_y > 100 or player_y < -100:
        dead = True


colliding = False

def Hitboxes(x1, y1, w1, h1, x2, y2, w2, h2):
    colliding = False
    if (y1 < y2 + h2) and (y2 < y1 + h1) and (x1 < x2 + w2) and (x2 < x1 + w1):
        colliding = True
    return(colliding)

def full_send(event=None):
    if mode == "main_menu":
        main_menu()
    elif mode == "loadouts":
        if loadout == 0:
            GD()
        else:
            loadouts_screen(event)


full_send()

time_warp = 0

while True:
    event = KEY_MATRIX.events.get()
    if event:
        if mode == "main_menu":
            if event.pressed:
                if event.key_number == 4:
                    main_menu_nav("up")
                    full_send()
                elif event.key_number == 1:
                    main_menu_nav("left")
                    full_send()
                elif event.key_number == 7:
                    main_menu_nav("down")
                    full_send()
                elif event.key_number == 8:
                    main_menu_nav("right")
                    full_send()
                elif event.key_number == 6:
                    selected_keymap = ALL_KEYMAPS[loadout]
                    mode = "loadouts"
                    camera_x = 0
                    camera_y = 0
                    time_warp = 0
                    dead = False
                    frames = 0
                    full_send()
            
        elif mode == "loadouts":
            if event.key_number == 0 and event.pressed:
                KEYBOARD.release_all()
                mode = "main_menu"
                full_send(event)
                continue
            
            if loadout == 0 and event.pressed:
                if event.key_number == 4:
                    if on_ground:
                        velocity = jump_height
                        on_ground = False
                elif event.key_number == 3:
                    if time_warp == 0:
                        time_warp = 0.25
                    elif time_warp == 0.25:
                        time_warp = 0.5
                    elif time_warp == 0.5:
                        time_warp = 1.0
                elif event.key_number == 6:
                    if time_warp == 1.0:
                        time_warp = 0.5
                    elif time_warp == 0.5:
                        time_warp = 0.25
                    elif time_warp == 0.25:
                        time_warp = 0
                elif event.key_number == 8:
                    if dead:
                        dead = False
                        player_y = 76
                        velocity = 0
                        camera_x = 0
                        camera_y = 0
                        frames = 0


            key = selected_keymap[event.key_number]
            if loadout != 0:
                if event.pressed:
                    KEYBOARD.press(key)
                    full_send(event)
                elif event.released:
                    KEYBOARD.release(key)
                    full_send(event)
    if mode == "loadouts" and loadout == 0:
        if not dead:
            # camera_x += 2.1 * game_speed
            camera_x += 1.8 * game_speed
            Player()
            GD()
        time.sleep(time_warp)
