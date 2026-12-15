# include <stdio.h>
# include "pico/stdlib.h"
# include "u8g2.h"
# include "hardware/gpio.h"

int main()
{
    stdio_init_all();

    while (true)
    {
        printf("Running?!?!?");
        sleep_ms(1000);
    }
}