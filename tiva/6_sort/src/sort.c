#include "sort.h"
#include "uart0.h"
#include <stdio.h>


void print_array(int32_t a[], int32_t size) {
    int32_t i;
    printf("[");
    for(i = 0; i<size; i++) {
        if(i == size - 1) {
            printf("%ld", a[i]);
        } else {
            printf("%ld, ", a[i]);
        }
    }
    printf("]\r\n");
}




void selection_sort(int32_t a[], int32_t l, int32_t r) {
    int32_t i, j, tmp;
    for(i = l; i<r; i++) {
        int32_t min = i;
        for(j = i+1; j<=r; j++) {
            if(a[j] < a[i]) min = j;
        }
        tmp = a[min];
        a[min] = a[i];
        a[i] = tmp;
    }
}


void insertion_sort(int32_t a[], int32_t l, int32_t r) {
    int32_t i, j, value;
    for(i = l + 1; i <= r; i++) {
        value = a[i];
        j = i - 1;
        while((j >= l) && (a[j] > value)) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = value;
    }
}
