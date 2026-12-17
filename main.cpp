# include <stdio.h>
# include "pico/stdlib.h"
# include "u8g2.h"
# include "hardware/gpio.h"
# include "pico/time.h"
# include "hardware/pio.h"
# include "blink.pio.h"
# include "hardware/clocks.h"

// SCL_PIN = 0
// SDA_PIN = 3

uint8_t u8g2_to_display(u8x8_t *display, uint8_t message, uint8_t number, void *data)
{
    switch(message)
    {
        case U8X8_MSG_GPIO_AND_DELAY_INIT:
            gpio_init(0);
            gpio_init(3);
            gpio_set_dir(0, GPIO_IN);
            gpio_set_dir(3, GPIO_IN);
            break;
        
        case U8X8_MSG_GPIO_I2C_CLOCK:

        case U8X8_MSG_GPIO_I2C_DATA:
            if (message == U8X8_MSG_GPIO_I2C_CLOCK)
            {
                uint8_t pin = 0;
                if (number == 0)
                {
                    gpio_put(pin, 0);
                    gpio_set_dir(pin, GPIO_OUT);
                }
                
                else
                {
                    gpio_set_dir(pin, GPIO_IN);
                }
            }

            else
            {
                uint8_t pin = 3;
                if (number == 0)
                {
                    gpio_put(pin, 0);
                    gpio_set_dir(pin, GPIO_OUT);
                }

                else
                {
                    gpio_set_dir(pin, GPIO_IN);
                }
            }
            break;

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

    float div = (float)clock_get_hz(clk_sys) / (32 * 100000);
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



int main()
{
    stdio_init_all();
    u8g2_t display;

    u8g2_Setup_ssd1306_i2c_128x32_univision_f(&display, U8G2_R0, u8x8_byte_sw_i2c, u8g2_to_display);

    u8g2_InitDisplay(&display);
    u8g2_SetPowerSave(&display, 0);
    u8g2_SetDrawColor(&display, 1);
    u8g2_DrawBox(&display, 0, 0, 128, 32);
    u8g2_SendBuffer(&display);
}