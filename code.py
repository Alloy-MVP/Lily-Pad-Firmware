import usb_hid
import keypad
import board
import busio
import bitbangio
import i2cdisplaybus
import adafruit_ssd1306
from adafruit_hid.keyboard import Keyboard
from adafruit_hid.keycode import Keycode

playing: bool = False
mode = "main_menu"
items = 0
loadout = 0

i2c = bitbangio.I2C(scl=board.D6, sda=board.D10)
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



ALL_KEYMAPS = [
    KEYMAP_DEFAULT,
    KEYMAP_LOADOUT_1
]

selected_keymap = ALL_KEYMAPS[0]

Options = ["GD", "1", "2", "SAVE", "3", "4"]
Boxes = [
    (4, 2, 36, 13),
    (46, 2, 36, 13),
    (88, 2, 36, 13),
    (4, 17, 36, 13),
    (46, 17, 36, 13),
    (88, 17, 36, 13)
]

def draw_main_menu():
    x, y, width, height = Boxes[0]

    display.fill(0)

    items = 0
    for (x, y, width, height) in Boxes:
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



draw_main_menu()

while True:
    event = KEY_MATRIX.events.get()
    if event:
        if mode == "main_menu":
            if event.pressed:
                if event.key_number == 4:
                    main_menu_nav("up")
                    draw_main_menu()
                elif event.key_number == 1:
                    main_menu_nav("left")
                    draw_main_menu()
                elif event.key_number == 7:
                    main_menu_nav("down")
                    draw_main_menu()
                elif event.key_number == 8:
                    main_menu_nav("right")
                    draw_main_menu()
            
        else:
            key = selected_keymap[event.key_number]
            if event.pressed:
                KEYBOARD.press(key)
            elif event.released:
                KEYBOARD.release(key)

