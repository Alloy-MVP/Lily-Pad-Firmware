import usb_hid
import keypad
import board
from adafruit_hid.keyboard import Keyboard
from adafruit_hid.keycode import Keycode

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

while True:
    event = KEY_MATRIX.events.get()
    if event:
        key = KEYMAP[event.key_number]
        if event.pressed:
            KEYBOARD.press(key)
        elif event.released:
            KEYBOARD.release(key)
