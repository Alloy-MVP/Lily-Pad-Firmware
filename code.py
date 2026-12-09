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

i2c = bitbangio.I2C(scl=board.D6, sda=board.D10)
display = adafruit_ssd1306.SSD1306_I2C(128, 32, i2c, addr=0x3C)

KEYBOARD = Keyboard(usb_hid.devices)

KEY_MATRIX = keypad.KeyMatrix(
    column_pins=(board.D3, board.D4, board.D5),
    row_pins=(board.D0, board.D1, board.D2),
    columns_to_anodes=True
)

KEYMAP = [
    Keycode.E,
    Keycode.A,
    None,
    Keycode.F,
    Keycode.B,
    None,
    Keycode.G,
    Keycode.C,
    Keycode.D
]


Options = ["GD", "1", "2", "3", "4", "5"]
Boxes = [
    (4, 2, 36, 13),
    (46, 2, 36, 13),
    (88, 2, 36, 13),
    (4, 17, 36, 13),
    (46, 17, 36, 13),
    (88, 17, 36, 13)
]

x, y, width, height = Boxes[0]

display.fill(0)

items = 0
for (x, y, width, height) in Boxes:
    display.rect(x, y, width, height, 1)
    display.text(Options[items], x+4, y+3, 1)
    items += 1

display.show()


while True:
    event = KEY_MATRIX.events.get()
    if event:
        key = KEYMAP[event.key_number]
        if event.pressed:
            KEYBOARD.press(key)
        elif event.released:
            KEYBOARD.release(key)

