# include <stdio.h>
# include "pico/stdlib.h"
# include "u8g2.h"
# include "hardware/gpio.h"
# include "pico/time.h"
# include "hardware/pio.h"
# include "blink.pio.h"
# include "hardware/clocks.h"
# include "tusb.h"
# include "bsp/board_api.h"
# include <cstring>
# include "pico/multicore.h"

u8g2_t display;

bool GD_menu = true;
int Display_FPS = 0;
int FPS = 0;
int Display_TPS = 0;
int TPS = 0;
int level = 0;
int loadout = 0;
int selected = 0;
bool is_on_floor = false;
bool colliding = false;
bool dead = false;
bool usb_keyboard_disabled = true;
const char* mode_text = "Main Menu";
bool keys_released = true;


uint8_t key_states[3][3] =
{
    {0, 0, 0},
    {0, 0, 0},
    {0, 0, 0}
};

uint8_t previous_key_states[3][3] =
{
    {0, 0, 0},
    {0, 0, 0},
    {0, 0, 0}
};

uint KEYS_PRESSED_ARRAY[7] = {};

const int Boxes[6][4] =
{
    {3, 2, 38, 12},
    {45, 2, 38, 12},
    {87, 2, 38, 12},
    {3, 18, 38, 12},
    {45, 18, 38, 12},
    {87, 18, 38, 12}
};

const int Boxes_select[6][4] =
{
    {1, 0, 42, 16},
    {43, 0, 42, 16},
    {85, 0, 42, 16},
    {1, 16, 42, 16},
    {43, 16, 42, 16},
    {85, 16, 42, 16}
};

const uint COLUMNS[3] = {29, 6, 7};
const uint ROWS[3] = {26, 27, 28};

const uint8_t KEYMAP_GD[3][3] =
{
    {HID_KEY_NONE, HID_KEY_NONE, 0},
    {HID_KEY_NONE, HID_KEY_NONE, 0},
    {HID_KEY_NONE, HID_KEY_NONE, HID_KEY_NONE}
};

const uint8_t LOADOUT_1[3][3] =
{
    {HID_KEY_NONE, HID_KEY_A, 0},
    {HID_KEY_SHIFT_LEFT, HID_KEY_W, 0},
    {HID_KEY_SPACE, HID_KEY_S, HID_KEY_D} 
};

const uint8_t LOADOUT_2[3][3] =
{
    {HID_KEY_NONE, HID_KEY_ARROW_LEFT, 0},
    {HID_KEY_ESCAPE, HID_KEY_ARROW_UP, 0},
    {HID_KEY_ENTER, HID_KEY_ARROW_DOWN, HID_KEY_ARROW_RIGHT} 
};

const uint8_t LOADOUT_3[3][3][2] =
{
    {{HID_KEY_NONE,0}, {HID_KEY_F3,HID_KEY_T}, {0,0}},
    {{HID_KEY_F3,HID_KEY_G}, {HID_KEY_F3,0}, {0,0}},
    {{HID_KEY_F3,HID_KEY_B}, {HID_KEY_F2,0}, {HID_KEY_F3,HID_KEY_A}}
};

const uint8_t LOADOUT_4[3][3] =
{
    {HID_KEY_NONE, HID_KEY_NONE, 0},
    {HID_KEY_NONE, HID_KEY_NONE, 0},
    {HID_KEY_NONE, HID_KEY_NONE, HID_KEY_NONE} 
};

const uint8_t LOADOUT_5[3][3] =
{
    {HID_KEY_NONE, HID_KEY_NONE, 0},
    {HID_KEY_NONE, HID_KEY_NONE, 0},
    {HID_KEY_NONE, HID_KEY_NONE, HID_KEY_NONE} 
};

int Level_Stats[4][3] =
{
    {50, 0, 26},
    {10, 0, 8},
    {20, 0, 95},
    {30, 0, 161}
};

char Level_Names[4][20] =
{
    "Testing",
    "First Level",
    "Second Level",
    "Third Level"
};

struct Level_Layout
{
    int x;
    int y;
    char object;
    char direction;
    int length;
};




const uint8_t (*KEYMAP)[3] = KEYMAP_GD;
const uint8_t (*KEYMAP_MACROS)[3][2] = LOADOUT_3;

uint8_t key_codes[6] = {0};
uint8_t previous_key_codes[6] = {0};
int keys_in_report = 0;

char const *string_desc_arr[] =
{
    (const char[]){0x09, 0x04},
    "Alloy",
    "Lily Pad",
    "123456",
};
static uint16_t _desc_str[32];

uint8_t display_data[32];
uint8_t data_index = 0;

enum MODES
{
    main_menu,
    loadouts,
    gd
};
MODES mode = main_menu;



// PIO & U8g2
enum
{
    I2C_SC0_SD0 = 0,
    I2C_SC0_SD1,
    I2C_SC1_SD0,
    I2C_SC1_SD1
};

uint8_t u8g2_to_display(u8x8_t *display, uint8_t message, uint8_t number, void *data)
{
    switch(message)
    {
        case U8X8_MSG_DELAY_MILLI:
            sleep_ms(number);
            break;
        
        case U8X8_MSG_DELAY_NANO:
            busy_wait_at_least_cycles(1);
            break;
        
        case U8X8_MSG_DELAY_I2C:
            if (number <= 2)
            {
                sleep_us(5);
            }

            else
            {
                busy_wait_at_least_cycles(156);
            }

            break;
    }
    return 1;
}

void PIO_I2C()
{
    PIO pio = pio0;
    uint sm = 0;
    uint offset = pio_add_program(pio, &i2c_program);
    pio_sm_config c = i2c_program_get_default_config(offset);

    sm_config_set_out_pins(&c, 3, 1);
    sm_config_set_set_pins(&c, 3, 1);
    sm_config_set_in_pins(&c, 3);
    sm_config_set_sideset_pins(&c, 0);
    sm_config_set_jmp_pin(&c, 3);

    sm_config_set_out_shift(&c, false, true, 16);
    sm_config_set_in_shift(&c, false, true, 8);

    float div = (float)clock_get_hz(clk_sys) / (32 * 400000);
    sm_config_set_clkdiv(&c, div);

    gpio_pull_up(0);
    gpio_pull_up(3);

    uint32_t both_pins = (1u << 0) | (1u << 3);
    
    pio_sm_set_pins_with_mask(pio, sm, both_pins, both_pins);
    pio_sm_set_pindirs_with_mask(pio, sm, both_pins, both_pins);
    pio_gpio_init(pio, 0);
    gpio_set_oeover(0, GPIO_OVERRIDE_INVERT);
    pio_gpio_init(pio, 3);
    gpio_set_oeover(3, GPIO_OVERRIDE_INVERT);
    pio_sm_set_pins_with_mask(pio, sm, 0, both_pins);

    pio_set_irq0_source_enabled(pio, (enum pio_interrupt_source) ((uint) pis_interrupt0 + sm), false);
    pio_set_irq1_source_enabled(pio, (enum pio_interrupt_source) ((uint) pis_interrupt0 + sm), false);
    pio_interrupt_clear(pio, sm);

    pio_sm_init(pio, sm, offset + i2c_offset_entry_point, &c);
    pio_sm_set_enabled(pio, sm, true);
}

bool PIO_I2C_ERROR_CHECK(PIO pio, uint sm)
{
    return pio_interrupt_get(pio, sm);
}

void PIO_I2C_RX_ENABLE(PIO pio, uint sm, bool en)
{
    if (en)
        hw_set_bits(&pio->sm[sm].shiftctrl, PIO_SM0_SHIFTCTRL_AUTOPUSH_BITS);
    else
        hw_clear_bits(&pio->sm[sm].shiftctrl, PIO_SM0_SHIFTCTRL_AUTOPUSH_BITS);
}

static inline void PIO_I2C_PUT16(PIO pio, uint sm, uint16_t data)
{
    while (pio_sm_is_tx_fifo_full(pio, sm))
        ;
    *(io_rw_16 *)&pio->txf[sm] = data;
}

void PIO_I2C_PUT(PIO pio, uint sm, uint16_t data)
{
    while (pio_sm_is_tx_fifo_full(pio, sm))
    {
        if (PIO_I2C_ERROR_CHECK(pio, sm))
        {
            return;
        }
    }

    if (PIO_I2C_ERROR_CHECK(pio, sm))
    {
        return;
    }

    *(io_rw_16 *)&pio->txf[sm] = data;
}

void PIO_I2C_START(PIO pio, uint sm)
{
    PIO_I2C_PUT(pio, sm, 2u << 10);
    PIO_I2C_PUT(pio, sm, set_scl_sda_program_instructions[I2C_SC1_SD0]);
    PIO_I2C_PUT(pio, sm, set_scl_sda_program_instructions[I2C_SC0_SD0]);
    PIO_I2C_PUT(pio, sm, pio_encode_mov(pio_isr, pio_null));
}

void PIO_I2C_STOP(PIO pio, uint sm)
{
    PIO_I2C_PUT(pio, sm, 2u << 10);
    PIO_I2C_PUT(pio, sm, set_scl_sda_program_instructions[I2C_SC0_SD0]);
    PIO_I2C_PUT(pio, sm, set_scl_sda_program_instructions[I2C_SC1_SD0]);
    PIO_I2C_PUT(pio, sm, set_scl_sda_program_instructions[I2C_SC1_SD1]);
}

static void PIO_I2C_WAIT(PIO pio, uint sm)
{
    pio->fdebug = 1u << (PIO_FDEBUG_TXSTALL_LSB + sm);
    while (!(pio->fdebug & 1u << (PIO_FDEBUG_TXSTALL_LSB + sm) || PIO_I2C_ERROR_CHECK(pio, sm)))
        tight_loop_contents();
}

void PIO_I2C_ERROR_RESUME(PIO pio, uint sm)
{
    pio_sm_drain_tx_fifo(pio, sm);
    pio_sm_exec(pio, sm, (pio->sm[sm].execctrl & PIO_SM0_EXECCTRL_WRAP_BOTTOM_BITS) >> PIO_SM0_EXECCTRL_WRAP_BOTTOM_LSB);
    pio_interrupt_clear(pio, sm);
}

int PIO_I2C_WRITE(PIO pio, uint sm, uint8_t addr, uint8_t *txbuf, uint len)
{
    int err = 0;
    PIO_I2C_START(pio, sm);
    PIO_I2C_RX_ENABLE(pio, sm, false);
    PIO_I2C_PUT16(pio, sm, (addr << 2) | 1u);
    
    while (len && !PIO_I2C_ERROR_CHECK(pio, sm))
    {
        if (!pio_sm_is_tx_fifo_full(pio, sm))
        {
            --len;
            PIO_I2C_PUT(pio, sm, (*txbuf++ << 1) | ((len == 0) << 9) | 1u);
        }
    }

    PIO_I2C_STOP(pio, sm);
    PIO_I2C_WAIT(pio, sm);

    if (PIO_I2C_ERROR_CHECK(pio, sm))
    {
        err = -1;
        PIO_I2C_ERROR_RESUME(pio, sm);
        PIO_I2C_STOP(pio, sm);
    }

    return err;
}

uint8_t u8g2_to_PIO(u8x8_t *display, uint8_t message, uint8_t number, void *data)
{
    uint8_t *DATA;

    switch(message)
    {
        case U8X8_MSG_BYTE_SEND:
            DATA = (uint8_t *)data;
            
            while(number > 0)
            {
                display_data[data_index++] = *DATA;
                DATA++;
                number--;
            }
            break;
        
        case U8X8_MSG_BYTE_START_TRANSFER:
            data_index = 0;
            break;
        
        case U8X8_MSG_BYTE_END_TRANSFER:
            PIO_I2C_WRITE(pio0, 0, u8x8_GetI2CAddress(display) >> 1, display_data, data_index);
            break;
    }
    return 1;
}



// TinyUSB (usb support)
tusb_desc_device_t const desc_device =
{
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,
    .bcdUSB             = 0x0200,
    .bDeviceClass       = 0x00,
    .bDeviceSubClass    = 0x00,
    .bDeviceProtocol    = 0x00,
    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,

    .idVendor           = 0xCafe,
    .idProduct          = 0x4001,
    .bcdDevice          = 0x0100,

    .iManufacturer      = 0x01,
    .iProduct           = 0x02,
    .iSerialNumber      = 0x03,

    .bNumConfigurations = 0x01
};

uint8_t const * tud_descriptor_device_cb(void)
{
  return (uint8_t const *) &desc_device;
}

uint8_t const desc_hid_report[] =
{
    TUD_HID_REPORT_DESC_KEYBOARD()
};

uint8_t const* tud_hid_descriptor_report_cb(uint8_t instance)
{
    (void) instance;
    return desc_hid_report;
}

enum
{
  ITF_NUM_HID,
  ITF_NUM_TOTAL
};
#define  CONFIG_TOTAL_LEN  (TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN)
#define EPNUM_HID   0x81

uint8_t const desc_configuration[] =
{
  TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, CONFIG_TOTAL_LEN, TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP, 100),

  TUD_HID_DESCRIPTOR(ITF_NUM_HID, 0, HID_ITF_PROTOCOL_KEYBOARD, sizeof(desc_hid_report), EPNUM_HID, CFG_TUD_HID_EP_BUFSIZE, 5)
};

uint8_t const * tud_descriptor_configuration_cb(uint8_t index)
{
  (void) index;

  return desc_configuration;
}

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    (void)langid;

    uint8_t chr_count;

    if (index == 0)
    {
        memcpy(&_desc_str[1], string_desc_arr[0], 2);
        chr_count = 1;
    }
    else
    {
        if (!(index < sizeof(string_desc_arr) / sizeof(string_desc_arr[0])))
            return NULL;

        const char *str = string_desc_arr[index];

        chr_count = strlen(str);
        if (chr_count > 31)
            chr_count = 31;

        for (uint8_t i = 0; i < chr_count; i++)
        {
            _desc_str[1 + i] = str[i];
        }
    }

    _desc_str[0] = (TUSB_DESC_STRING << 8) | (2 * chr_count + 2);

    return _desc_str;
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen) {
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)reqlen;
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t const* buffer, uint16_t bufsize) {
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)bufsize;
}



// Keys
void PINS_SETUP()
{
    for (int i = 0; i < 3; i++)
    {
        gpio_init(COLUMNS[i]);
        gpio_set_dir(COLUMNS[i], GPIO_IN);
        gpio_pull_up(COLUMNS[i]);
    }

    for (int i = 0; i < 3; i++)
    {
        gpio_init(ROWS[i]);
        gpio_set_dir(ROWS[i], GPIO_OUT);
        gpio_put(ROWS[i], 1);
    }
}

void KEY_UPDATES()
{
    TPS++;
    for (int i = 0; i < 6; i++)
    {
        key_codes[i] = 0;
    }

    keys_in_report = 0;

    for (int row = 0; row < 3; ++row)
    {
        gpio_put(ROWS[row], 0);
        sleep_us(20);

        for (int column = 0; column < 3; ++column)
        {
            if (!gpio_get(COLUMNS[column]))
            {
                key_states[row][column] = 1;

                if (keys_in_report < 6)
                {
                    if (loadout == 3)
                    {
                        for (int i = 0; i < 2; i++)
                        {
                            if (KEYMAP_MACROS[row][column][i] != 0 && keys_in_report < 6)
                            {
                                key_codes[keys_in_report++] = KEYMAP_MACROS[row][column][i];
                            }
                        }
                    }

                    else
                    {
                        key_codes[keys_in_report++] = KEYMAP[row][column];
                    }
                }
            }

            else
            {
                key_states[row][column] = 0;
            }
        }
        gpio_put(ROWS[row], 1);
    }
}

bool KEYS_CHANGED()
{
    for (int i = 0; i < 6; i++)
    {
        if (key_codes[i] != previous_key_codes[i])
        {
            return true;
        }
    }
    return false;
}

void KEYS_PRESSED()
{
    for (int row = 0; row < 3; ++row)
    {
        for (int column = 0; column < 3; ++column)
        {
            if (key_states[row][column] != previous_key_states[row][column] && key_states[row][column] == 1)
            {
                if (row == 0 && column == 0)
                {
                    KEYS_PRESSED_ARRAY[0] = 5;
                }

                else if(row == 0 && column == 1)
                {
                    KEYS_PRESSED_ARRAY[1] = 1;
                }

                else if(row == 1 && column == 0)
                {
                    KEYS_PRESSED_ARRAY[2] = 6;
                }

                else if(row == 1 && column == 1)
                {
                    KEYS_PRESSED_ARRAY[3] = 2;
                }

                else if(row == 2 && column == 0)
                {
                    KEYS_PRESSED_ARRAY[4] = 7;
                }

                else if(row == 2 && column == 1)
                {
                    KEYS_PRESSED_ARRAY[5] = 3;
                }

                else if(row == 2 && column == 2)
                {
                    KEYS_PRESSED_ARRAY[6] = 4;
                }

            }
        }
    }

    for (int row = 0; row < 3; ++row)
    {
        for (int column = 0; column < 3; ++column)
        {
            previous_key_states[row][column] = key_states[row][column];
        }
    }
}

void KEYMAP_SWITCHER()
{
    switch(loadout)
    {
        case 0:
            KEYMAP = KEYMAP_GD;
            mode_text = "GD";
            break;

        case 1:
            KEYMAP = LOADOUT_1;
            mode_text = "Loadout 1";
            break;
        
        case 2:
            KEYMAP = LOADOUT_2;
            mode_text = "Loadout 2";
            break;
        
        case 3:
            KEYMAP_MACROS = LOADOUT_3;
            mode_text = "Loadout 3";
            break;
        
        case 4:
            KEYMAP = LOADOUT_4;
            mode_text = "Loadout 4";
            break;

        case 5:
            KEYMAP = LOADOUT_5;
            mode_text = "Loadout 5";
            break;
    }
}

bool KEYS_HELD()
{
    for (int row = 0; row < 3; ++row)
    {
        for (int column = 0; column < 3; ++column)
        {
            if (key_states[row][column] == 1)
            {
                return true;
            }
        }
    }
    return false;
}

void KEY_REPORT_CLEAR()
{
    for (int i = 0; i < 6; i++)
    {
        previous_key_codes[i] = 0;
    }

    if (tud_hid_ready())
    {
        tud_hid_keyboard_report(0, 0, previous_key_codes);
    }
}



void u8g2_DrawStr_INT(u8g2_t *display, int x, int y, int number, bool centered, bool percent)
{
    char empty_sack[20];
    if (percent)
    {
        snprintf(empty_sack, sizeof(empty_sack), "%d%%", number);
    }
    else
    {
        snprintf(empty_sack, sizeof(empty_sack), "%d", number);
    }
    int leveltext_width = u8g2_GetStrWidth(display, empty_sack);
    int x_centered = (128 - leveltext_width) / 2;
    int X;
    if (centered)
    {
        X = x_centered;
    }
    else
    {
        X = x;
    }
    u8g2_DrawStr(display, X, y, empty_sack);
}




Level_Layout Test[100] =
{
    {50, 131, '_', '\0', 5},
    {61, 126, '^', 'u', 0},
    {67, 126, '^', 'd', 0},
    {73, 126, '^', 'l', 0},
    {79, 126, '^', 'r', 0},
    {85, 126, '#', '\0', 0},
    {91, 126, '*', 'u', 0},
    {97, 126, '*', 'd', 0},
    {103, 126, '*', 'l', 0},
    {109, 126, '*', 'r', 0},
    {115, 126, '<', '\0', 0},
    {121, 126, '>', '\0', 1},
    {121, 120, '>', '\0', 2},
    {121, 114, '>', '\0', 3},
    {121, 108, '>', '\0', 4},
    {127, 126, 'p', 'u', 0},
    {133, 126, 'p', 'd', 0},
    {139, 126, 'p', 'l', 0},
    {145, 126, 'p', 'r', 0},
    {151, 126, 'o', '\0', 0},
    {157, 121, 'O', 'l', 0},
    {151, 116, 'O', 'u', 0},
    {163, 126, 'd', 'u', 0},
    {163, 120, 'd', 'd', 0},
    {163, 114, 'd', 'l', 0},
    {163, 108, 'd', 'r', 0}
};

Level_Layout Level1[100] =
{
    {50, 131, '_', 'u', 200},
    // {80, 26, '#', '\0', 0},
    // {100, 21, '#', '\0', 0},
    // {120, 16, '#', '\0', 0},
    // {125, 16, '#', '\0', 0},
    {72, 120, '^', 'd', 0},
    {80, 126, '^', 'u', 0},
    {85, 126, '^', 'u', 0},
    {91, 127, '^', 'u', 0},
    {130, 126, '^', 'u', 0},
    {135, 126, '^', 'u', 0},
    {140, 126, '^', 'u', 0},
};

Level_Layout Level2[500] =
{
    {50, 70, '#', 'd', 0},
    {55, 70, '#', 'd', 0},
    {60, 70, '#', 'd', 0},
    {65, 70, '#', 'd', 0},
    {70, 70, '#', 'd', 0},
    {75, 70, '#', 'd', 0},
    {80, 70, '#', 'd', 0},
    {85, 70, '#', 'd', 0},
    {90, 70, '#', 'd', 0},
    {95, 70, '#', 'd', 0},
    {100, 70, '#', 'd', 0},
    {105, 70, '#', 'd', 0},
    {110, 70, '#', 'd', 0},
    {115, 70, '#', 'd', 0},
    {120, 70, '#', 'd', 0},
    {125, 70, '#', 'd', 0},
    {130, 70, '#', 'd', 0},
    {135, 70, '#', 'd', 0},
    {140, 70, '#', 'd', 0},
    {145, 70, '#', 'd', 0},
    {150, 70, '#', 'd', 0},
    {155, 70, '#', 'd', 0},
    {160, 70, '#', 'd', 0},
    {165, 70, '#', 'd', 0},
    {170, 70, '#', 'd', 0},
    {175, 70, '#', 'd', 0},
    {180, 70, '#', 'd', 0},
    {185, 70, '#', 'd', 0},
    {190, 70, '#', 'd', 0},
    {195, 70, '#', 'd', 0},
    {200, 70, '#', 'd', 0},
    {205, 70, '#', 'd', 0},
    {210, 70, '#', 'd', 0},
    {215, 70, '#', 'd', 0},
    {220, 70, '#', 'd', 0},
    {225, 70, '#', 'd', 0},
    {230, 70, '#', 'd', 0},
    {235, 70, '#', 'd', 0},
    {240, 70, '#', 'd', 0},
    {245, 70, '#', 'd', 0},
    {250, 70, '#', 'd', 0},
    {255, 70, '#', 'd', 0},
    {260, 70, '#', 'd', 0},
    {265, 70, '#', 'd', 0},
    {270, 70, '#', 'd', 0},
    {275, 70, '#', 'd', 0},
    {280, 70, '#', 'd', 0},
    {285, 70, '#', 'd', 0},
    {290, 70, '#', 'd', 0},
    {295, 70, '#', 'd', 0},
    {300, 70, '#', 'd', 0},

    {100, 98, '#', 'd', 0},
    {105, 98, '#', 'd', 0},
    {110, 98, '#', 'd', 0},
    {115, 98, '#', 'd', 0},
    {120, 98, '#', 'd', 0},
    {125, 98, '#', 'd', 0},
    {130, 98, '#', 'd', 0},
    {135, 98, '#', 'd', 0},
    {140, 98, '#', 'd', 0},
    {145, 98, '#', 'd', 0},
    {150, 98, '#', 'd', 0},
    {155, 98, '#', 'd', 0},
    {160, 98, '#', 'd', 0},
    {165, 98, '#', 'd', 0},
    {170, 98, '#', 'd', 0},
    {175, 98, '#', 'd', 0},
    {180, 98, '#', 'd', 0},
    {185, 98, '#', 'd', 0},
    {190, 98, '#', 'd', 0},
    {195, 98, '#', 'd', 0},
    {200, 98, '#', 'd', 0},
    {205, 98, '#', 'd', 0},
    {210, 98, '#', 'd', 0},
    {215, 98, '#', 'd', 0},
    {220, 98, '#', 'd', 0},
    {225, 98, '#', 'd', 0},
    {230, 98, '#', 'd', 0},
    {235, 98, '#', 'd', 0},
    {240, 98, '#', 'd', 0},
    {245, 98, '#', 'd', 0},
    {250, 98, '#', 'd', 0},

    {100, 93, '^', 'u', 0},
    {130, 93, '^', 'u', 0},
    {160, 93, '^', 'u', 0},
    {190, 93, '^', 'u', 0},
    {220, 93, '^', 'u', 0},
    {250, 93, '^', 'u', 0},

    {115, 75, '^', 'd', 0},
    {145, 75, '^', 'd', 0},
    {175, 75, '^', 'd', 0},
    {205, 75, '^', 'd', 0},
    {235, 75, '^', 'd', 0},


    {50, 131, '_', 'u', 1000},
    {70, 121, 'O', 'l', 8},
    {300, 121, 'O', 'l', 2},
    {100, 126, '^', 'u', 0}

};

Level_Layout Level3[500] =
{
    // {50, 131, '_', 'u', 200},
    {50, 126, '#', 'u', 0},
    {55, 126, '#', 'u', 0},
    {60, 126, '#', 'u', 0},
    {65, 126, '#', 'u', 0},
    {70, 126, '#', 'u', 0},
    {75, 126, '#', 'u', 0},
    {80, 126, '#', 'u', 0},
    {85, 126, '#', 'u', 0},
    {90, 126, '#', 'u', 0},
    {95, 126, '#', 'u', 0},
    {100, 126, '#', 'u', 0},
    {105, 126, '#', 'u', 0},
    {110, 126, '#', 'u', 0},
    {115, 126, '#', 'u', 0},
    {120, 126, '#', 'u', 0},
    {125, 126, '#', 'u', 0},
    {130, 126, '#', 'u', 0},
    {135, 126, '#', 'u', 0},
    {140, 126, '#', 'u', 0},
    {145, 126, '#', 'u', 0},
    {150, 126, '#', 'u', 0},
    {155, 126, '#', 'u', 0},
    {160, 126, '#', 'u', 0},
    {165, 126, '#', 'u', 0},
    {170, 126, '#', 'u', 0},
    {175, 126, '#', 'u', 0},
    {180, 126, '#', 'u', 0},
    {185, 126, '#', 'u', 0},
    {190, 126, '#', 'u', 0},
    {195, 126, '#', 'u', 0},
    {200, 126, '#', 'u', 0},
    {205, 126, '#', 'u', 0},
    {210, 126, '#', 'u', 0},
    {215, 126, '#', 'u', 0},
    {220, 126, '#', 'u', 0},
    {225, 126, '#', 'u', 0},
    {230, 126, '#', 'u', 0},
    {235, 126, '#', 'u', 0},
    {240, 126, '#', 'u', 0},
    {245, 126, '#', 'u', 0},
    {250, 126, '#', 'u', 0},
    {255, 126, '#', 'u', 0},
    {260, 126, '#', 'u', 0},
    {265, 126, '#', 'u', 0},
    {270, 126, '#', 'u', 0},
    {275, 126, '#', 'u', 0},
    {280, 126, '#', 'u', 0},
    {285, 126, '#', 'u', 0},
    {290, 126, '#', 'u', 0},
    {295, 126, '#', 'u', 0},
    {300, 126, '#', 'u', 0},
    {305, 126, '#', 'u', 0},
    {310, 126, '#', 'u', 0},
    {315, 126, '#', 'u', 0},
    {320, 126, '#', 'u', 0},
    {325, 126, '#', 'u', 0},
    {330, 126, '#', 'u', 0},
    {335, 126, '#', 'u', 0},
    {340, 126, '#', 'u', 0},
    {345, 126, '#', 'u', 0},
    {350, 126, '#', 'u', 0},
    {355, 126, '#', 'u', 0},
    {360, 126, '#', 'u', 0},
    {365, 126, '#', 'u', 0},
    {370, 126, '#', 'u', 0},
    {375, 126, '#', 'u', 0},
    {380, 126, '#', 'u', 0},
    {385, 126, '#', 'u', 0},
    {390, 126, '#', 'u', 0},
    {395, 126, '#', 'u', 0},
    {400, 126, '#', 'u', 0},
    {405, 126, '#', 'u', 0},
    {410, 126, '#', 'u', 0},
    {415, 126, '#', 'u', 0},
    {420, 126, '#', 'u', 0},
    {425, 126, '#', 'u', 0},
    {430, 126, '#', 'u', 0},
    {435, 126, '#', 'u', 0},
    {440, 126, '#', 'u', 0},
    {445, 126, '#', 'u', 0},
    {450, 126, '#', 'u', 0},
    {455, 126, '#', 'u', 0},
    {460, 126, '#', 'u', 0},
    {465, 126, '#', 'u', 0},
    {470, 126, '#', 'u', 0},
    {475, 126, '#', 'u', 0},
    {480, 126, '#', 'u', 0},
    {485, 126, '#', 'u', 0},
    {490, 126, '#', 'u', 0},
    {495, 126, '#', 'u', 0},
    {500, 126, '#', 'u', 0},
    {505, 126, '#', 'u', 0},
    {510, 126, '#', 'u', 0},
    {515, 126, '#', 'u', 0},
    {520, 126, '#', 'u', 0},
    {525, 126, '_', 'u', 1475},

    // {50, 100, '_', 'd', 70},
    {50, 100, '#', 'd', 0},
    {55, 100, '#', 'd', 0},
    {60, 100, '#', 'd', 0},
    {65, 100, '#', 'd', 0},
    {70, 100, '#', 'd', 0},
    {75, 100, '#', 'd', 0},
    {80, 100, '#', 'd', 0},
    {85, 100, '#', 'd', 0},
    {90, 100, '#', 'd', 0},
    {95, 100, '#', 'd', 0},
    {100, 100, '#', 'd', 0},
    {105, 100, '#', 'd', 0},
    {110, 100, '#', 'd', 0},
    {115, 100, '#', 'd', 0},
    {130, 90, '#', 'd', 0},
    {145, 80, '#', 'd', 0},
    {160, 70, '#', 'd', 0},
    {165, 70, '#', 'd', 0},
    {170, 70, '#', 'd', 0},
    {175, 70, '#', 'd', 0},
    {180, 70, '#', 'd', 0},
    {185, 70, '#', 'd', 0},
    // {90, 105, '*', 'd', 0},
    // {95, 105, '*', 'd', 0},
    // {100, 105, '*', 'd', 0},
    {80, 116, 'O', 'l', 0},
    {75, 121, 'O', 'l', 7},
    {170, 75, 'O', 'l', 1},
    {220, 121, '>', '\0', 2},
    {270, 121, '>', '\0', 3},
    {320, 121, '>', '\0', 4},
    {370, 121, '>', '\0', 1},
    {400, 121, 'p', 'u', 0},
    {450, 121, 'p', 'u', 1},
    {500, 121, 'p', 'u', 2},
    {550, 121, 'p', 'u', 3},
    {555, 121, 'p', 'u', 3},
    {560, 121, 'p', 'u', 3},
    {565, 121, 'p', 'u', 3},
    {570, 121, 'p', 'u', 3},
    {575, 121, 'p', 'u', 3},
    {580, 121, 'p', 'u', 3},
    {585, 121, 'p', 'u', 3},
    {590, 121, 'p', 'u', 3},
    {595, 121, 'p', 'u', 3},
    {600, 121, 'p', 'u', 3},
    {550, 100, 'p', 'd', 3},
    {555, 100, 'p', 'd', 3},
    {560, 100, 'p', 'd', 3},
    {565, 100, 'p', 'd', 3},
    {570, 100, 'p', 'd', 3},
    {575, 100, 'p', 'd', 3},
    {580, 100, 'p', 'd', 3},
    {585, 100, 'p', 'd', 3},
    {590, 100, 'p', 'd', 3},
    {595, 100, 'p', 'd', 3},
    {600, 100, 'p', 'd', 3},
    
    {605, 100, 'p', 'd', 3},
    {610, 100, 'p', 'd', 3},
    {615, 100, 'p', 'd', 3},

    {650, 110, 'o', 'u', 0},
    {700, 110, 'o', 'u', 1},
    {750, 110, 'o', 'u', 2},
    {825, 110, 'o', 'u', 3},

    {860, 30, 'p', 'd', 3},
    {855, 30, 'p', 'd', 3},
    {850, 30, 'p', 'd', 3},
    {845, 30, 'p', 'd', 3}
};

Level_Layout* ALL_LEVELS[] =
{
    Test,
    Level1,
    Level2,
    Level3
};


float player_y = 121;
float player_x = 5;
float camera_x = 0;
float camera_y = player_y - 19;

void LEVEL()
{
    for (int i = 0; i < Level_Stats[level][2]; i++)
    {
        int x = ALL_LEVELS[level][i].x - camera_x;
        int y = ALL_LEVELS[level][i].y - camera_y;
        char object = ALL_LEVELS[level][i].object;
        char direction = ALL_LEVELS[level][i].direction;
        int length = ALL_LEVELS[level][i].length;
        
        if (!(x < 0) && x < 130)
        {
            if (object == '_')
            {
                if (direction == 'u')
                {
                    u8g2_DrawHLine(&display, x, y, length);
                }
                
                else if (direction == 'd')
                {
                    u8g2_DrawHLine(&display, x, y + 4, length);
                }
            }

            else if (object == '^')
            {
                if (direction == 'u')
                {
                    u8g2_DrawHLine(&display, x, y+4, 5);
                    u8g2_DrawLine(&display, x, y+4, x+2, y);
                    u8g2_DrawLine(&display, x+2, y, x+4, y+4);
                }

                else if (direction == 'd')
                {
                    u8g2_DrawHLine(&display, x, y, 5);
                    u8g2_DrawLine(&display, x+1, y, x+2, y+4);
                    u8g2_DrawLine(&display, x+2, y+4, x+3, y);
                }

                else if (direction == 'l')
                {
                    u8g2_DrawVLine(&display, x+4, y, 5);
                    u8g2_DrawLine(&display, x+4, y, x, y+2);
                    u8g2_DrawLine(&display, x, y+2, x+4, y+4);
                }

                else if (direction == 'r')
                {
                    u8g2_DrawVLine(&display, x, y, 5);
                    u8g2_DrawLine(&display, x, y+1, x+4, y+2);
                    u8g2_DrawLine(&display, x+4, y+2, x, y+3);
                }
            }

            else if (object == '*')
            {
                if (direction == 'u')
                {
                    u8g2_DrawHLine(&display, x, y+4, 5);
                    u8g2_DrawLine(&display, x, y+4, x+2, y+2);
                    u8g2_DrawLine(&display, x+2, y+2, x+4, y+4);
                }

                else if (direction == 'd')
                {
                    u8g2_DrawHLine(&display, x, y, 5);
                    u8g2_DrawLine(&display, x, y, x+2, y+2);
                    u8g2_DrawLine(&display, x+2, y+2, x+4, y);
                }

                else if (direction == 'l')
                {
                    u8g2_DrawVLine(&display, x+4, y, 5);
                    u8g2_DrawLine(&display, x+4, y, x+2, y+2);
                    u8g2_DrawLine(&display, x+2, y+2, x+4, y+4);
                }

                else if (direction == 'r')
                {
                    u8g2_DrawVLine(&display, x, y, 5);
                    u8g2_DrawLine(&display, x, y, x+2, y+2);
                    u8g2_DrawLine(&display, x+2, y+2, x, y+4);
                }
            }

            else if (object == '#')
            {
                u8g2_DrawBox(&display, x, y, 5, 5);
            }

            else if (object == '<')
            {
                u8g2_DrawLine(&display, x+2, y, x, y+2);
                u8g2_DrawLine(&display, x+2, y+4, x, y+2);
            }

            else if (object == '>' && length == 1)
            {
                u8g2_DrawLine(&display, x, y, x+2, y+2);
                u8g2_DrawLine(&display, x, y+4, x+2, y+2);
            }

            else if (object == '>' && length == 2)
            {
                u8g2_DrawLine(&display, x, y, x+2, y+2);
                u8g2_DrawLine(&display, x, y+4, x+2, y+2);
                u8g2_DrawLine(&display, x+3, y, x+5, y+2);
                u8g2_DrawLine(&display, x+3, y+4, x+5, y+2);
            }

            else if (object == '>' && length == 3)
            {
                u8g2_DrawLine(&display, x, y, x+2, y+2);
                u8g2_DrawLine(&display, x, y+4, x+2, y+2);
                u8g2_DrawLine(&display, x+3, y, x+5, y+2);
                u8g2_DrawLine(&display, x+3, y+4, x+5, y+2);
                u8g2_DrawLine(&display, x+6, y, x+8, y+2);
                u8g2_DrawLine(&display, x+6, y+4, x+8, y+2);
            }

            else if (object == '>' && length == 4)
            {
                u8g2_DrawLine(&display, x, y, x+2, y+2);
                u8g2_DrawLine(&display, x, y+4, x+2, y+2);
                u8g2_DrawLine(&display, x+3, y, x+5, y+2);
                u8g2_DrawLine(&display, x+3, y+4, x+5, y+2);
                u8g2_DrawLine(&display, x+6, y, x+8, y+2);
                u8g2_DrawLine(&display, x+6, y+4, x+8, y+2);
                u8g2_DrawLine(&display, x+9, y, x+11, y+2);
                u8g2_DrawLine(&display, x+9, y+4, x+11, y+2);
            }

            else if (object == 'p')
            {
                if (direction == 'u')
                {
                    u8g2_DrawHLine(&display, x, y+4, 5);
                    u8g2_DrawHLine(&display, x+1, y+3, 3);
                }

                else if (direction == 'd')
                {
                    u8g2_DrawHLine(&display, x, y, 5);
                    u8g2_DrawHLine(&display, x+1, y+1, 3);
                }
                
                else if (direction == 'l')
                {
                    u8g2_DrawVLine(&display, x+4, y, 5);
                    u8g2_DrawVLine(&display, x+3, y+1, 3);
                }

                else if (direction == 'r')
                {
                    u8g2_DrawVLine(&display, x, y, 5);
                    u8g2_DrawVLine(&display, x+1, y+1, 3);
                }
            }

            else if (object == 'o')
            {
                u8g2_DrawCircle(&display, x+2, y+2, 2, U8G2_DRAW_ALL);
                u8g2_DrawPixel(&display, x+2, y+2);
            }

            else if (object == 'O')
            {
                if (direction == 'l')
                {
                    u8g2_DrawEllipse(&display, x+2, y+5, 2, 4, U8G2_DRAW_ALL);
                }

                else if (direction == 'u')
                {
                    u8g2_DrawEllipse(&display, x+5, y+2, 4, 2, U8G2_DRAW_ALL);
                }
            }

            else if (object == 'd')
            {
            u8g2_DrawDisc(&display, x+2, y+2, 2, U8G2_DRAW_ALL);
            u8g2_SetDrawColor(&display, 0);

            if (direction == 'r')
            {
                u8g2_DrawLine(&display, x+2, y+1, x+3, y+2);
                u8g2_DrawLine(&display, x+2 ,y+3, x+3, y+2);
            }

            else if (direction == 'l')
            {
                u8g2_DrawLine(&display, x+2, y+1, x+1, y+2);
                u8g2_DrawLine(&display, x+2, y+3, x+1, y+2);
            }

            else if (direction == 'd')
            {
                u8g2_DrawLine(&display, x+1, y+2, x+2, y+3);
                u8g2_DrawLine(&display, x+3, y+2, x+2, y+3);
            }

            else if (direction == 'u')
            {
                u8g2_DrawLine(&display, x+1, y+2, x+2, y+1);
                u8g2_DrawLine(&display, x+3, y+2, x+2, y+1);
            }

            u8g2_SetDrawColor(&display, 1);
            }
        }
    }
}

float velocity = 0;
float gravity = 0.01;
float jump_velocity = -0.5;
int airtime_frames = 0;
int frames = 0;
// int max_height = 26;
float last_player_y = 15;
float last_player_x = 5;
float camera_speed = 0.2165;
bool reversed_gravity = false;
float game_speed = 1.0;
bool pad_orb_impulse = false;
bool colliding_pad = false;
bool colliding_orb = false;
bool ufo_floor = false;
char gamemode = 'c';
// c = cube
// u = ufo
// s = ship
// S = spider
// w = wave
// r = robot
// b = ball



void RESPAWN()
{
    player_y = 121;
    camera_x = 0;
    camera_y = player_y - 19;
    is_on_floor = false;
    dead = false;
    airtime_frames = 0;
    frames = 0;
    reversed_gravity = false;
    velocity = 0;
    game_speed = 1.0;
    colliding = false;
    colliding_orb = false;
    colliding_pad = false;
    pad_orb_impulse = false;
    gamemode = 'c';
}

void PLAYER()
{
    if (gamemode == 'c')
    {
        u8g2_DrawFrame(&display, 50, player_y - camera_y, 5, 5);
    }
    
    else if (gamemode == 'u')
    {
        if (!reversed_gravity)
        {
            u8g2_DrawFrame(&display, 50, player_y - camera_y, 5, 5);
            u8g2_DrawEllipse(&display, 52, (player_y - camera_y) + 5, 4, 2, U8G2_DRAW_ALL);
        }

        else if (reversed_gravity)
        {
            u8g2_DrawFrame(&display, 50, player_y - camera_y, 5, 5);
            u8g2_DrawEllipse(&display, 52, (player_y - camera_y), 4, 2, U8G2_DRAW_ALL);   
        }
    }

    else if (gamemode == 'b')
    {
        u8g2_DrawCircle(&display, 52, (player_y - camera_y) + 2, 2, U8G2_DRAW_ALL);
    }

    else if (gamemode == 'r')
    {
        if (!reversed_gravity)
        {
            u8g2_DrawFrame(&display, 50, player_y - camera_y, 5, 4);
            u8g2_DrawPixel(&display, 51, (player_y - camera_y) + 5);
            u8g2_DrawPixel(&display, 53, (player_y - camera_y) + 5);
        }

        else if (reversed_gravity)
        {
            u8g2_DrawFrame(&display, 50, (player_y - camera_y) + 1, 5, 4);
            u8g2_DrawPixel(&display, 51, (player_y - camera_y));
            u8g2_DrawPixel(&display, 53, (player_y - camera_y));
        }
    }
    // u8g2_DrawStr_INT(&display, 0, 6, frames, false, false);
    // u8g2_DrawStr_INT(&display, 20, 6, airtime_frames, false, false);
    // u8g2_DrawStr_INT(&display, 60, 26, is_on_floor, false, false);
}

void MAIN_MENU()
{
    // u8g2_ClearBuffer(&display);
    u8g2_DrawStr(&display, 19, 10, "GD");
    u8g2_DrawStr(&display, 48, 10, "Loadout1");
    u8g2_DrawStr(&display, 90, 10, "Loadout2");
    u8g2_DrawStr(&display, 6, 26, "Loadout3");
    u8g2_DrawStr(&display, 48, 26, "Loadout4");
    u8g2_DrawStr(&display, 90, 26, "Loadout5");
    for (int i = 0; i < 6; i++)
    {
        int x = Boxes[i][0];
        int y = Boxes[i][1];
        int width = Boxes[i][2];
        int height = Boxes[i][3];
        u8g2_DrawRFrame(&display, x, y, width, height, 2);
    }
    int X = Boxes_select[selected][0];
    int Y = Boxes_select[selected][1];
    int WIDTH = Boxes_select[selected][2];
    int HEIGHT = Boxes_select[selected][3];
    u8g2_DrawRFrame(&display, X, Y, WIDTH, HEIGHT, 2);
    // u8g2_SendBuffer(&display);
}

void LOADOUTS()
{
    u8g2_DrawStr(&display, 73, 6, mode_text);
    u8g2_DrawVLine(&display, 70, 0, 32);

    u8g2_DrawRFrame(&display, 73, 22, 10, 10, 2);
    u8g2_DrawRFrame(&display, 84, 11, 10, 10, 2);
    u8g2_DrawRFrame(&display, 84, 22, 10, 10, 2);
    u8g2_DrawRFrame(&display, 95, 22, 10, 10, 2);
    u8g2_DrawRFrame(&display, 117, 0, 10, 10, 2);
    u8g2_DrawRFrame(&display, 117, 11, 10, 10, 2);
    u8g2_DrawRFrame(&display, 117, 22, 10, 10, 2);

    if (loadout == 1)
    {
        u8g2_DrawStr(&display, 76, 29, "A");
        u8g2_DrawStr(&display, 87, 18, "W");
        u8g2_DrawStr(&display, 87, 29, "S");
        u8g2_DrawStr(&display, 98, 29, "D");

        u8g2_DrawHLine(&display, 120, 19, 3);
        u8g2_DrawVLine(&display, 120, 16, 3);
        u8g2_DrawVLine(&display, 122, 16, 3);
        u8g2_DrawLine(&display, 121, 13, 123, 15);
        u8g2_DrawLine(&display, 121, 13, 119, 15);

        u8g2_DrawHLine(&display, 119, 28, 6);
        u8g2_DrawPixel(&display, 119, 27);
        u8g2_DrawPixel(&display, 124, 27);
    }

    else if (loadout == 2)
    {
        u8g2_DrawStr(&display, 75, 29, "<");
        u8g2_DrawHLine(&display, 76, 26, 6);

        u8g2_DrawLine(&display, 89, 13, 91, 15);
        u8g2_DrawLine(&display, 89, 13, 87, 15);
        u8g2_DrawVLine(&display, 89, 14, 6);

        u8g2_DrawLine(&display, 89, 29, 91, 27);
        u8g2_DrawLine(&display, 89, 29, 87, 27);
        u8g2_DrawVLine(&display, 89, 23, 6);

        u8g2_DrawStr(&display, 100, 29, ">");
        u8g2_DrawHLine(&display, 96, 26, 6);

        u8g2_DrawLine(&display, 119, 13, 125, 19);
        u8g2_DrawLine(&display, 125, 13, 119, 19);

        u8g2_DrawStr(&display, 118, 30, "<");
        u8g2_DrawHLine(&display, 119, 27, 6);
        u8g2_DrawVLine(&display, 124, 24, 3);
    }

    else if(loadout == 3)
    {
        u8g2_DrawStr(&display, 76, 29, "T");
        u8g2_DrawStr(&display, 86, 18, "F3");
        u8g2_DrawStr(&display, 86, 29, "F2");
        u8g2_DrawStr(&display, 98, 29, "A");
        u8g2_DrawStr(&display, 120, 18, "G");
        u8g2_DrawStr(&display, 120, 29, "B");
        
        u8g2_DrawStr(&display, 0, 6, "F3+T:Reload Packs");
        u8g2_DrawStr(&display, 0, 13, "F3+A:Reload Chunk");
        u8g2_DrawStr(&display, 0, 20, "F3+G:Chunk Border");
        u8g2_DrawStr(&display, 0, 27, "F3+B:Hitboxes");
    }

    u8g2_SetDrawColor(&display, 2);
    if (key_states[0][1] == 1)
    {
        u8g2_DrawBox(&display, 74, 23, 8, 8);
    }

    if (key_states[1][1] == 1)
    {
        u8g2_DrawBox(&display, 85, 12, 8, 8);
    }

    if (key_states[2][1] == 1)
    {
        u8g2_DrawBox(&display, 85, 23, 8, 8);
    }

    if (key_states[2][2] == 1)
    {
        u8g2_DrawBox(&display, 96, 23, 8, 8);
    }

    if (key_states[1][0] == 1)
    {
        u8g2_DrawBox(&display, 118, 12, 8, 8);
    }

    if (key_states[2][0] == 1)
    {
        u8g2_DrawBox(&display, 118, 23, 8, 8);
    }
    u8g2_SetDrawColor(&display, 1);
}

void GD()
{
    if (GD_menu)
    {
        u8g2_DrawTriangle(&display, 1, 16, 5, 12, 5, 20);
        u8g2_DrawTriangle(&display, 126, 16, 122, 12, 122, 20);

        u8g2_DrawRBox(&display, 24, 0, 80, 15, 4);


        u8g2_SetDrawColor(&display, 0);
        int leveltext_width = u8g2_GetStrWidth(&display, Level_Names[level]);
        int x_centered = (128 - leveltext_width) / 2;
        u8g2_DrawStr(&display, x_centered, 10, Level_Names[level]);
        u8g2_SetDrawColor(&display, 1);

        u8g2_DrawStr_INT(&display, 60, 22, Level_Stats[level][0], true, true);
        u8g2_DrawRBox(&display, 24, 25, (Level_Stats[level][0] * 80) / 100, 5, 2);
        u8g2_DrawRFrame(&display, 24, 25, 80, 5, 2);
    }

    else
    {
        PLAYER();
        LEVEL();
    }
}

void mode_change()
{
    if (mode == main_menu)
    {
        usb_keyboard_disabled = true;

        for (int i = 0; i < 7; i++)
        {
            if (KEYS_PRESSED_ARRAY[i] == 2)
            {
                if (selected - 3 >= 0)
                {
                    selected -= 3;
                }
            }

            else if (KEYS_PRESSED_ARRAY[i] == 1)
            {
                if (selected - 1 >= 0)
                {
                    selected -= 1;
                }
            }

            else if (KEYS_PRESSED_ARRAY[i] == 3)
            {
                if (selected + 3 <= 5)
                {
                    selected += 3;
                }
            }

            else if (KEYS_PRESSED_ARRAY[i] == 4)
            {
                if (selected + 1 <= 5)
                {
                    selected++;
                }
            }

            else if (KEYS_PRESSED_ARRAY[i] == 7)
            {
                loadout = selected;
                KEYMAP_SWITCHER();

                if (loadout == 0)
                {
                    mode = gd;
                    keys_released = false;
                    KEY_REPORT_CLEAR();
                }
                else
                {
                    mode = loadouts;
                    keys_released = false;
                    KEY_REPORT_CLEAR();
                }
            }
        }
    }

    else if (mode == loadouts)
    {
        usb_keyboard_disabled = false;

        for (int i = 0; i < 7; i++)
        {
            if (KEYS_PRESSED_ARRAY[i] == 5)
            {
                mode = main_menu;
                keys_released = false;
                KEY_REPORT_CLEAR();
            }
        }
    }

    else if (mode == gd)
    {
        usb_keyboard_disabled = true;

        for (int i = 0; i < 7; i++)
        {
            if (KEYS_PRESSED_ARRAY[i] == 5)
            {
                if (!GD_menu)
                {
                    GD_menu = true;
                }

                else
                {
                    mode = main_menu;
                    keys_released = false;
                    KEY_REPORT_CLEAR();
                }
            }

            else if (KEYS_PRESSED_ARRAY[i] == 1 && GD_menu)
            {
                if (level > 0)
                {
                    level--;
                }
            }

            else if (KEYS_PRESSED_ARRAY[i] == 4 && GD_menu)
            {
                if (level < 3)
                {
                    level++;
                }
            }

            else if (KEYS_PRESSED_ARRAY[i] == 7 && GD_menu)
            {
                RESPAWN();
                GD_menu = false;
            }
        }
    }

    for (int i = 0; i < 7; i++)
    {
        KEYS_PRESSED_ARRAY[i] = 0;
    }
}

void PHYSICS()
{
    if (level != 0)
    {
        last_player_y = player_y;
        last_player_x = camera_x + 50;
        colliding = false;
        ufo_floor = true;
        int Y = 0;

        if (reversed_gravity)
        {
            gravity = -0.01;
            jump_velocity = 0.5;
        }

        else if (!reversed_gravity)
        {
            gravity = 0.01;
            jump_velocity = -0.5;
        }

        // if (player_y < 24 && velocity >= 0)
        // {
        //     dead = true;
        // }

        if (dead)
        {
            is_on_floor = true;
            velocity = 0;
        }

        if (!is_on_floor)
        {
            if (!(gamemode == 'r' && key_states[1][1] && ((velocity > -0.1 && !reversed_gravity)||(velocity < 0.1 && reversed_gravity))))
            {
                velocity += gravity;
            }
            player_y += velocity;
            airtime_frames++;
        }

        if (key_states[1][1])
        {
            if (gamemode == 'c' && is_on_floor)
            {
                is_on_floor = false;
                velocity += jump_velocity;
            }

            else if (gamemode == 'u' && !previous_key_states[1][1])
            {
                is_on_floor = false;
                velocity = jump_velocity;
            }

            else if (gamemode == 'b' && is_on_floor)
            {
                is_on_floor = false;
                reversed_gravity = !reversed_gravity;
                if (reversed_gravity)
                {
                    velocity = -0.01;
                }
                
                else if (!reversed_gravity)
                {
                    velocity = 0.01;
                }
                colliding = false;
            }

            else if (gamemode == 'r' && is_on_floor && !previous_key_states[1][1])
            {
                is_on_floor = false;
                velocity = jump_velocity / 2.0;
            }
        }

        if (key_states[2][2])
        {
            RESPAWN();
        }

        if (!dead)
        {
            camera_x += camera_speed * game_speed;
            frames++;
        }

        player_x = camera_x + 50;
        is_on_floor = false;
        colliding_pad = false;
        colliding_orb = false;

        for (int i = 0; i < Level_Stats[level][2]; i++)
        {
            int x = ALL_LEVELS[level][i].x;
            int y = ALL_LEVELS[level][i].y;
            char object = ALL_LEVELS[level][i].object;
            char direction = ALL_LEVELS[level][i].direction;
            int length = ALL_LEVELS[level][i].length;

            if (object == '_')
            {
                if (
                    player_x < x + length &&
                    x < player_x + 5 &&
                    player_y <= y + 5 &&
                    y <= player_y + 5
                )
                {
                    if (player_x < x + length && player_x + 5 > x && last_player_y+5 <= y && player_y + 5 >= y && velocity >= 0)
                    {
                        // colliding from top
                        if (direction == 'u' && (gamemode == 'c' || gamemode == 'r') && !reversed_gravity && !(velocity < 0))
                        {
                            colliding = true;
                            Y = y - 5;
                        }

                        else if (direction == 'u' && gamemode == 'u' && !(velocity < 0))
                        {
                            colliding = true;
                            ufo_floor = !reversed_gravity;
                            Y = y - 5;
                        }

                        else if (gamemode == 'b')
                        {
                            colliding = true;
                            Y = y - 5;
                        }

                        else
                        {
                            dead = true;
                            colliding = true;
                        }
                    }

                    else if (player_y == y - 5 && !(velocity < 0))
                    {
                        if (direction == 'u')
                        {
                            if ((gamemode == 'c' || gamemode == 'r') && !reversed_gravity)
                            {
                            colliding = true;
                                Y = y - 5;  
                            }

                            else if (gamemode == 'u')
                            {
                                colliding = true;
                                ufo_floor = !reversed_gravity;
                                Y = y - 5;
                            }
                        }
                        
                        else if (gamemode == 'b')
                        {
                            colliding = true;
                            Y = y - 5;
                        }
                    }

                    else if (player_x < x + length && player_x + 5 > x && last_player_y >= y + 1 && player_y < y + 1)
                    {
                        // colliding from bottom
                        if (direction == 'd' && (gamemode == 'c' || gamemode == 'r') && reversed_gravity && !(velocity > 0))
                        {
                            colliding = true;
                            Y = y + 5;
                        }

                        else if (direction == 'd' && gamemode == 'u' && !(velocity > 0))
                        {
                            colliding = true;
                            ufo_floor = reversed_gravity;
                            Y = y + 5;
                        }

                        else if (gamemode == 'b')
                        {
                            colliding = true;
                            Y = y + 5;
                        }

                        else
                        {
                            dead = true;
                            colliding = true;
                        }
                    }

                    else if (player_y == y + 5 && !(velocity > 0))
                    {
                        if (direction == 'd')
                        {
                            if ((gamemode == 'c' || gamemode == 'r') && reversed_gravity)
                            {
                            colliding = true;
                                Y = y + 5;  
                            }

                            else if (gamemode == 'u')
                            {
                                colliding = true;
                                ufo_floor = reversed_gravity;
                                Y = y + 5;
                            }
                        }
                        
                        else if (gamemode == 'b')
                        {
                            colliding = true;
                            Y = y + 5;
                        }
                    }

                    else if (last_player_x + 5 < x && player_x + 5 > x && player_y + 5 > y && player_y < y + 1)
                    {
                        // colliding from left
                        dead = true;
                        colliding = true;
                    }

                    else if (last_player_x > x + length && player_x < x + length && player_y + 5 > y && player_y < y + 1)
                    {
                        // colliding from right
                        dead = true;
                        colliding = true;
                    }
                }
            }

            else if (object == '^')
            {
                if (direction == 'u' && player_x < x + 4 && x + 1 < player_x + 5 && y + 2 < player_y + 5 && player_y < y + 5)
                {
                    dead = true;
                    colliding = true;
                }

                else if (direction == 'd' && x + 1 < player_x + 5 && player_x < x + 4 && y < player_y + 5 && player_y < y + 3)
                {
                    dead = true;
                    colliding = true;
                }

                else if (direction == 'l' && x + 2 < player_x + 5 && player_x < x + 5 && y + 1 < player_y + 5 && player_y < y + 4)
                {
                    dead = true;
                    colliding = true;
                }

                else if (direction == 'r' && x < player_x + 5 && player_x < x + 3 && y + 1 < player_y + 5 && player_y < y + 4)
                {
                    dead = true;
                    colliding = true;
                }
            }

            else if (object == '*')
            {
                if (direction == 'u' && x + 1 < player_x + 5 && player_x < x + 4 && y + 3 < player_y + 5 && player_y < y + 5)
                {
                    dead = true;
                    colliding = true;
                }

                else if (direction == 'd' && x + 1 < player_x + 5 && player_x < x + 4 && y < player_y + 5 && player_y < y + 2)
                {
                    dead = true;
                    colliding = true;
                }

                else if (direction == 'l' && x < player_x + 5 && player_x < x + 2 && y + 1 < player_y + 5 && player_y < y + 4)
                {
                    dead = true;
                    colliding = true;
                }

                else if (direction == 'r' && x + 3 < player_x + 5 && player_x < x + 5 && y + 1 < player_y + 5 && player_y < y + 4)
                {
                    dead = true;
                    colliding = true;
                }
            }

            else if (object == '#')
            {
                if (
                    player_x < x + 5 &&
                    x < player_x + 5 &&
                    player_y <= y + 5 &&
                    y <= player_y + 5
                )
                {
                    if (player_x < x + 5 && player_x + 5 > x && last_player_y+5 <= y && player_y + 5 >= y && !(velocity < 0))
                    {
                        // colliding from top
                        if (direction == 'u' && (gamemode == 'c' || gamemode == 'r') && !reversed_gravity && !(velocity < 0))
                        {
                            colliding = true;
                            Y = y - 5;
                        }

                        else if (direction == 'u' && gamemode == 'u' && !(velocity < 0))
                        {
                            colliding = true;
                            ufo_floor = !reversed_gravity;
                            Y = y - 5;
                        }

                        else if (gamemode == 'b')
                        {
                            colliding = true;
                            Y = y - 5;
                        }

                        else
                        {
                            dead = true;
                            colliding = true;
                        }
                    }

                    else if (player_y == y - 5 && !(velocity < 0))
                    {
                        if (direction == 'u')
                        {
                            if ((gamemode == 'c' || gamemode == 'r') && !reversed_gravity)
                            {
                            colliding = true;
                                Y = y - 5;  
                            }

                            else if (gamemode == 'u')
                            {
                                colliding = true;
                                ufo_floor = !reversed_gravity;
                                Y = y - 5;
                            }
                        }
                        
                        else if (gamemode == 'b')
                        {
                            colliding = true;
                            Y = y - 5;
                        }
                    }

                    else if (player_x < x + 5 && player_x + 5 > x && last_player_y >= y + 5 && player_y < y + 5 && !(velocity > 0))
                    {
                        // colliding from bottom
                        if (direction == 'd' && (gamemode == 'c' || gamemode == 'r') && reversed_gravity && !(velocity > 0))
                        {
                            colliding = true;
                            Y = y + 5;
                        }

                        else if (direction == 'd' && gamemode == 'u' && !(velocity > 0))
                        {
                            colliding = true;
                            ufo_floor = reversed_gravity;
                            Y = y + 5;
                        }

                        else if (gamemode == 'b')
                        {
                            colliding = true;
                            Y = y + 5;
                        }

                        else
                        {
                            dead = true;
                            colliding = true;
                        }
                    }

                    else if (player_y == y + 5 && !(velocity > 0))
                    {
                        if (direction == 'd')
                        {
                            if ((gamemode == 'c' || gamemode == 'r') && reversed_gravity)
                            {
                            colliding = true;
                                Y = y + 5;  
                            }

                            else if (gamemode == 'u')
                            {
                                colliding = true;
                                ufo_floor = reversed_gravity;
                                Y = y + 5;
                            }
                        }
                        
                        else if (gamemode == 'b')
                        {
                            colliding = true;
                            Y = y + 5;
                        }
                    }

                    else if (last_player_x + 5 < x && player_x + 5 > x && player_y + 5 > y && player_y < y + 5)
                    {
                        // colliding from left
                        dead = true;
                        colliding = true;
                    }

                    else if (last_player_x > x + 5 && player_x < x + 5 && player_y + 5 > y && player_y < y + 5)
                    {
                        // colliding from right
                        dead = true;
                        colliding = true;
                    }
                }
            }

            else if (object == 'O')
            {
                if (direction == 'l' && x < player_x + 5 && player_x < x + 5 && y < player_y + 5 && player_y < y + 9)
                {
                    if (length == 0)
                    {
                        reversed_gravity = true;
                        velocity = 0;
                        colliding = false;
                    }

                    else if (length == 1)
                    {
                        reversed_gravity = false;
                        velocity = 0;
                        colliding = false;
                    }

                    else if (length == 2)
                    {
                        // cube
                        gamemode = 'c';
                    }

                    else if (length == 3)
                    {
                        // ufo
                        gamemode = 'u';
                    }

                    else if (length == 4)
                    {
                        // ship
                    }

                    else if (length == 5)
                    {
                        // spider
                    }

                    else if (length == 6)
                    {
                        // wave
                    }

                    else if (length == 7)
                    {
                        // robot
                        gamemode = 'r';
                    }

                    else if (length == 8)
                    {
                        // ball
                        gamemode = 'b';
                    }
                }
            }

            else if (object == '<')
            {
                if (x < player_x + 5 && player_x < x + 3 && y < player_y + 5 && player_y < y + 5)
                {
                    game_speed = 0.807;
                }
            }

            else if (object == '>')
            {
                if (length == 1 && x < player_x + 5 && player_x < x + 3 && y < player_y + 5 && player_y < y + 5)
                {
                    game_speed = 1.0;
                }

                else if (length == 2 && x < player_x + 5 && player_x < x + 6 && y < player_y + 5 && player_y < y + 5)
                {
                    game_speed = 1.243;
                }

                else if (length == 3 && x < player_x + 5 && player_x < x + 9 && y < player_y + 5 && player_y < y + 5)
                {
                    game_speed = 1.502;
                }

                else if (length == 4 && x < player_x + 5 && player_x < x + 12 && y < player_y + 5 && player_y < y + 5)
                {
                    game_speed = 1.857;
                }
            }

            else if (object == 'p')
            {
                if (direction == 'u' && x < player_x + 5 && player_x < x + 5 && y + 3 < player_y + 5 && player_y < y + 5)
                {
                    colliding_pad = true;

                    if (length == 0 && !pad_orb_impulse)
                    {
                        pad_orb_impulse = true;
                        is_on_floor = false;
                        colliding = false;
                        
                        if (!reversed_gravity)
                        {
                            velocity = -0.465;
                        }

                        else if (reversed_gravity)
                        {
                            velocity = 0.465;
                        }
                    }

                    else if (length == 1 && !pad_orb_impulse)
                    {
                        pad_orb_impulse = true;
                        is_on_floor = false;
                        colliding = false;
                        
                        if (!reversed_gravity)
                        {
                            velocity = -0.716;
                        }

                        else if (reversed_gravity)
                        {
                            velocity = 0.716;
                        }
                    }

                    else if (length == 2 && !pad_orb_impulse)
                    {
                        pad_orb_impulse = true;
                        is_on_floor = false;
                        colliding = false;
                        
                        if (!reversed_gravity)
                        {
                            velocity = -0.894;
                        }

                        else if (reversed_gravity)
                        {
                            velocity = 0.894;
                        }
                    }

                    else if (length == 3 && !pad_orb_impulse)
                    {
                        reversed_gravity = true;
                        pad_orb_impulse = true;
                        velocity = 0;
                        is_on_floor = false;
                        colliding = false;
                    }
                }

                else if (direction == 'd' && x < player_x + 5 && player_x < x + 5 && y < player_y + 5 && player_y < y + 2)
                {
                    colliding_pad = true;

                    if (length == 0 && !pad_orb_impulse)
                    {
                        pad_orb_impulse = true;
                        is_on_floor = false;
                        colliding = false;
                        
                        if (!reversed_gravity)
                        {
                            velocity = -0.465;
                        }

                        else if (reversed_gravity)
                        {
                            velocity = 0.465;
                        }
                    }

                    else if (length == 1 && !pad_orb_impulse)
                    {
                        pad_orb_impulse = true;
                        is_on_floor = false;
                        colliding = false;
                        
                        if (!reversed_gravity)
                        {
                            velocity = -0.716;
                        }

                        else if (reversed_gravity)
                        {
                            velocity = 0.716;
                        }
                    }

                    else if (length == 2 && !pad_orb_impulse)
                    {
                        pad_orb_impulse = true;
                        is_on_floor = false;
                        colliding = false;
                        
                        if (!reversed_gravity)
                        {
                            velocity = -0.894;
                        }

                        else if (reversed_gravity)
                        {
                            velocity = 0.894;
                        }
                    }

                    else if (length == 3 && !pad_orb_impulse)
                    {
                        reversed_gravity = false;
                        pad_orb_impulse = true;
                        velocity = 0;
                        is_on_floor = false;
                        colliding = false;
                    }
                }
            }

            else if (object == 'o')
            {
                if (x < player_x + 5 && player_x < x + 5 && y < player_y + 5 && player_y < y + 5)
                {
                    colliding_orb = true;

                    if (length == 0 && !pad_orb_impulse && key_states[1][1])
                    {
                        pad_orb_impulse = true;
                        is_on_floor = false;
                        colliding = false;
                        
                        if (!reversed_gravity)
                        {
                            velocity = -0.360;
                        }

                        else if (reversed_gravity)
                        {
                            velocity = 0.360;
                        }
                    }

                    else if (length == 1 && !pad_orb_impulse && key_states[1][1])
                    {
                        pad_orb_impulse = true;
                        is_on_floor = false;
                        colliding = false;
                        
                        if (!reversed_gravity)
                        {
                            velocity = -0.5;
                        }

                        else if (reversed_gravity)
                        {
                            velocity = 0.5;
                        }
                    }

                    else if (length == 2 && !pad_orb_impulse && key_states[1][1])
                    {
                        pad_orb_impulse = true;
                        is_on_floor = false;
                        colliding = false;
                        
                        if (!reversed_gravity)
                        {
                            velocity = -0.690;
                        }

                        else if (reversed_gravity)
                        {
                            velocity = 0.690;
                        }
                    }

                    else if (length == 3 && !pad_orb_impulse && key_states[1][1])
                    {
                        if (direction == 'u')
                        {
                            reversed_gravity = true;
                        }
                        else if (direction == 'd')
                        {
                            reversed_gravity = false;
                        }
                        
                        pad_orb_impulse = true;
                        velocity = 0;
                        is_on_floor = false;
                        colliding = false;
                    }
                }
            }
        }

        if (!colliding_pad && !colliding_orb)
        {
            pad_orb_impulse = false;
        }


        if (colliding && !dead)
        {
            if (ufo_floor || gamemode != 'u')
            {
                is_on_floor = true;
            }
            velocity = 0;
            player_y = Y;
            // camera_y = player_y - 26;
            colliding = false;
        }

        int display_y = player_y - camera_y;

        if (display_y < 4)
        {
            camera_y = player_y - 4;
        }
        else if (display_y > 28)
        {
            camera_y = player_y - 19;
        }

        // if (max_height > player_y)
        // {
        //     max_height = player_y;
        // }
    }
}

void CORE_1()
{
    double delta_time = 1.0 / 240.0;
    double start_time = time_us_64() / 1000000.0;
    double accumulator = 0.0;

    while (true)
    {

        double new_time = time_us_64() / 1000000.0;
        double frame_time = new_time - start_time;

        if (frame_time > 0.25)
        {
            frame_time = 0.25;
        }
        start_time = new_time;
        accumulator += frame_time;

        while (accumulator >= delta_time)
        {
            KEY_UPDATES();
            if (mode == gd && !GD_menu)
            {
                PHYSICS();
            }
            KEYS_PRESSED();
            accumulator -= delta_time;
        }
    }
}




int main()
{
    stdio_init_all();
    board_init();
    const tusb_rhport_init_t rh_init = {
    .role = TUSB_ROLE_DEVICE,
    .speed = TUSB_SPEED_FULL
    };
    tud_rhport_init(BOARD_TUD_RHPORT, &rh_init);
    PIO_I2C();
    PINS_SETUP();

    u8g2_Setup_ssd1306_i2c_128x32_univision_f(&display, U8G2_R0, u8g2_to_PIO, u8g2_to_display);

    u8g2_InitDisplay(&display);
    u8g2_SetPowerSave(&display, 0);

    u8g2_ClearBuffer(&display);
    u8g2_SetDrawColor(&display, 1);
    u8g2_SetFont(&display, u8g2_font_4x6_tf);
    u8g2_SendBuffer(&display);

    uint64_t previous_time = time_us_64();

    multicore_launch_core1(CORE_1);

    while (true)
    {
        tud_task();

        u8g2_ClearBuffer(&display);

        if (!KEYS_HELD() && !keys_released)
        {
            keys_released = true;
        }

        mode_change();


        if (tud_hid_ready() && KEYS_CHANGED() && !usb_keyboard_disabled && keys_released)
        {
            tud_hid_keyboard_report(0, 0, key_codes);

            for (int i = 0; i < 6; i++)
            { 
                previous_key_codes[i] = key_codes[i];
            }
        }


        if (mode == main_menu)
        {
            MAIN_MENU();
        }

        else if (mode == loadouts)
        {
            LOADOUTS();
        }

        else if (mode == gd)
        {
            GD();
        }
        
        u8g2_DrawStr_INT(&display, 110, 6, Display_FPS, false, false);
        u8g2_DrawStr_INT(&display, 90, 6, Display_TPS, false, false);
        u8g2_SendBuffer(&display);

        FPS++;

        if (time_us_64() - previous_time >= 1000000)
        {
            Display_FPS = FPS;
            Display_TPS = TPS;
            FPS = 0;
            TPS = 0;
            previous_time = time_us_64();
        }
    }
}