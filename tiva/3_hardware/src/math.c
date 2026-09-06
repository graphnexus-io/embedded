#include "math.h"
#include <stdint.h>


#define TAB_SIZE (21)

const int32_t IxTab[TAB_SIZE] = {
    0, 13, 26, 38, 51, 64, 77, 90, 102, 
    115, 128, 141, 154, 166, 179, 192, 
    205, 218, 230, 243, 256
};

const int32_t IyTab[TAB_SIZE] = {
    0, 39, 75, 103, 121, 127, 121, 103,
    75, 39, 0, -39, -75, -103, -121, -127,
    -121, -103, -75, -39, 0
};



int32_t sin(int32_t x) {
    int32_t x1, x2, y1, y2;
    for(int i = 0; i < (TAB_SIZE - 1); i++) {
        if( ( (x >= IxTab[i]) && (x<= IxTab[i+1]) ) ) {
            x1 = IxTab[i];
            x2 = IxTab[i+1];
            y1 = IyTab[i];
            y2 = IyTab[i+1];
        }
    }

    return y1 + ((y2 - y1)*  (x - x1)) / (x2 - x1);
}