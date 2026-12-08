import usb_hid
import keypad
import board
import busio
import bitbangio
import i2cdisplaybus
import adafruit_ssd1306
from adafruit_hid.keyboard import Keyboard
from adafruit_hid.keycode import Keycode


i2c = bitbangio.I2C(scl=board.D6, sda=board.D10)
display = adafruit_ssd1306.SSD1306_I2C(128, 32, i2c, addr=0x3C)

display.fill(1)
display.show()

while True:
    pass

# KEYBOARD = Keyboard(usb_hid.devices)

# KEY_MATRIX = keypad.KeyMatrix(
#     column_pins=(board.D3, board.D4, board.D5),
#     row_pins=(board.D0, board.D1, board.D2),
#     columns_to_anodes=True
# )

# KEYMAP = [
#     Keycode.E,
#     Keycode.A,
#     None,
#     Keycode.F,
#     Keycode.B,
#     None,
#     Keycode.G,
#     Keycode.C,
#     Keycode.D
# ]

# while True:
#     event = KEY_MATRIX.events.get()
#     if event:
#         key = KEYMAP[event.key_number]
#         if event.pressed:
#             KEYBOARD.press(key)
#         elif event.released:
#             KEYBOARD.release(key)

