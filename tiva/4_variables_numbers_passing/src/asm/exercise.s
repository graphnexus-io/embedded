.syntax unified
.cpu cortex-m4
.fpu fpv4-sp-d16
.thumb

.extern uart0_puts
.extern uart0_gets
.extern uart0_put_int32
.equ BUFFER_SIZE, 32
.equ local_sum_SUM, 0
.equ local_sum_N, 4






.section .text.circle_area, "ax", %progbits
.align 2
.global circle_area
.type circle_area, %function
.thumb_func
circle_area:
    vmul.f32 s1, s0, s0
    vldr s2, .Lcircle_pi
    vmul.f32 s0, s1, s2
    bx lr

.align 2
.Lcircle_pi:
    .float 3.14159265
.size circle_area, . - circle_area



.section .text.enable_fpu, "ax", %progbits
.align 2
.global enable_fpu
.type enable_fpu, %function
.thumb_func
enable_fpu:
    LDR R0, =0xE000ED88
    LDR R1, [R0]
    ORR R1, R1, #(0xF << 20)
    STR R1, [R0]
    DSB
    ISB
    bx LR
.size enable_fpu, . - enable_fpu




.section .text.local_sum, "ax", %progbits
.align 2
.global local_sum
.type local_sum, %function
.thumb_func
local_sum:
    push {R4, R5, R11, LR}
    sub SP, #8
    mov r11, SP

    mov r0, #0
    str r0, [r11, #local_sum_SUM]

    mov r1, #1000
    str r1, [r11, #local_sum_N]

local_sum_loop:
    ldr r0, [r11, #local_sum_SUM]
    ldr r1, [r11, #local_sum_N]
    add r0, r1
    str r0, [r11, #local_sum_SUM]
    subs r1, #1
    str r1, [r11, #local_sum_N]

    bne local_sum_loop
    ldr r0, [r11, #local_sum_SUM]
    add SP, #8
    
    pop {R4, R5, R11, LR}
    bx LR
.size local_sum, . - local_sum


.section .text.rectangle_perimeter, "ax", %progbits
.align 2
.global rectangle_perimeter
.type rectangle_perimeter, %function
.thumb_func

rectangle_perimeter:
    adds r0, r0, r1
    lsls r0, r0, #1
    bx lr

.size rectangle_perimeter, . - rectangle_perimeter


.section .text.show_pi, "ax", %progbits
.align 2
.global show_pi
.type show_pi, %function
.thumb_func

show_pi:
    push {r4, lr}

    ldr r0, =pi_text
    bl uart0_puts

    pop {r4, pc}

.size show_pi, . - show_pi


.section .text.show_e, "ax", %progbits
.align 2
.global show_e
.type show_e, %function
.thumb_func

show_e:
    push {r4, lr}

    ldr r0, =e_text
    bl uart0_puts

    pop {r4, pc}

.size show_e, . - show_e


.section .text.four_in_column, "ax", %progbits
.align 2
.global four_in_column
.type four_in_column, %function
.thumb_func
four_in_column:
    push {r4, r5, r6, lr}

    movs r4, #4
    ldr  r5, =four_numbers

loop:
    ldr r0, [r5]
    bl uart0_put_int32

    ldr r0, =endline
    bl uart0_puts

    adds r5, r5, #4
    subs r4, r4, #1
    bne loop

    pop {r4, r5, r6, pc}


.size four_in_column, . - four_in_column


.section .text.aex3, "ax", %progbits
.align 2
.global aex3
.type aex3, %function
.thumb_func
aex3:
    push {r4, r5, r6, lr}
    ldr r0, =aex3_enter_number
    bl uart0_puts

    ldr r0, =aex3_buffer
    movs r1, #32
    bl uart0_gets

    ldr r0, =aex3_you_entered_number
    bl uart0_puts

    ldr r0, =aex3_buffer
    bl uart0_puts

    ldr r0, =endline
    bl uart0_puts

    pop {r4, r5, r6, pc}


.size aex3, . - aex3


.section .text.aex4, "ax", %progbits
.align 2
.global aex4
.type aex4, %function
.thumb_func
aex4:
    push {r4, r5, lr}
    ldr r0, =aex3_enter_number
    bl uart0_puts

    ldr r0, =aex4_buffer
    movs r1, #AEX4_BUFFER_SIZE
    bl uart0_gets

    ldr r0, =aex4_buffer
    bl uart0_puts

    ldr r0, =aex4_you_entered_number
    bl uart0_puts

    pop {r4, r5, pc}
.size aex4, . - aex4


.section .text.aprint_registers, "ax", %progbits
.align 2
.global aprint_registers
.type aprint_registers, %function
.thumb_func
aprint_registers:
    push {r4, r5, lr}

    ldr r0, =ar0
    bl uart0_puts
    movs r0, r0
    bl uart0_put_int32
    ldr r0, =endline
    bl uart0_puts

    ldr r0, =ar1
    bl uart0_puts
    movs r0, r1
    bl uart0_put_int32
    ldr r0, =endline
    bl uart0_puts


    pop {r4, r5, pc}
.size aprint_registers, . - aprint_registers




.section .text.other, "ax", %progbits
.align 2
.global other
.type other, %function
.thumb_func
other:
    mov r0, #100 // sets r0 to 100
    add r0, #1 // r0 = r0 + 1
    add r0, r1, #10 // r0 = r1 + 10
    mov r1, #100
    mul r0, r0, r1// r0 = r0*r1

.size other, . - other




.section .rodata.math_text, "a", %progbits
.align 2

pi_text:
    .asciz "3.14\r\n"

e_text:
    .asciz "2.7\r\n"

endline:
    .asciz "\r\n"

four_numbers:
    .word 25
    .word -10
    .word 300
    .word -2147483648

.section .rodata.aex3, "a", %progbits
.align 2
aex3_enter_number:
    .asciz "Enter a number: "
aex3_you_entered_number:
    .asciz "You entered the number: "


.section .rodata.aex4, "a", %progbits
.align 2
aex4_enter_number:
    .asciz "Enter a number: "
aex4_you_entered_number:
    .asciz " - This is the number you entered\r\n"
  
.section .rodata.aprint_registers, "a", %progbits
.align 2
ar0:
    .asciz "r0: "
ar1:
    .asciz "r1: "
  


.section .bss.aex3
.align 2
aex3_buffer:
    .space BUFFER_SIZE


.section .bss.aex4
.align 2
aex4_buffer:
    .space BUFFER_SIZE
aex4_buffer_end:




.equ AEX4_BUFFER_SIZE, aex4_buffer - aex4_buffer_end
