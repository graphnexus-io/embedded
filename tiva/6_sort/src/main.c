#include <stdint.h>
#include <stdio.h>

#include "gpio.h"
#include "uart0.h"
#include "systick.h"
#include "exercise.h"
#include "sort.h"



static void profile_selection_sort() {
    int32_t a[] = {100, 99, 98, 97, 96, 95, 94, 93, 92, 91, 90, 89, 88, 87, 86, 85, 84, 83, 82, 81, 80, 79, 78, 77, 76, 75, 74, 73, 72, 71, 70, 69, 68, 67, 66, 65, 64, 63, 62, 61, 60, 59, 58, 57, 56, 55, 54, 53, 52, 51, 50, 49, 48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 34, 33, 32, 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
    gpio_leds_write(0U);
    gpio_leds_write(PF_DEBUG_PIN);
    selection_sort(a, 0, 99);
    gpio_leds_write(0U);
    print_array(a, 10);
}


static void profile_insertion_sort() {
    int32_t a[] = {100, 99, 98, 97, 96, 95, 94, 93, 92, 91, 90, 89, 88, 87, 86, 85, 84, 83, 82, 81, 80, 79, 78, 77, 76, 75, 74, 73, 72, 71, 70, 69, 68, 67, 66, 65, 64, 63, 62, 61, 60, 59, 58, 57, 56, 55, 54, 53, 52, 51, 50, 49, 48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 34, 33, 32, 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
    gpio_leds_write(0U);
    gpio_leds_write(PF_DEBUG_PIN);
    insertion_sort(a, 0, 99);
    gpio_leds_write(0U);
    print_array(a, 10);
}

int main(void)
{

    enable_fpu();
    gpio_init();
    uart0_init();
    systick_init();


    for (;;) {
        // gpio_leds_write(PF_DEBUG_PIN);
        // systick_wait_ms(500U);
        // gpio_leds_write(0U);
        // systick_wait_ms(500U);
        // profile_selection_sort();
        systick_wait_ms(500U);
        profile_insertion_sort();
    }
}
