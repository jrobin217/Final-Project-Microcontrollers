;; Boilerplate code for switches procedures

        .thumb                          ; generate Thumb-2 code
        .global initSwitches

        .text                           ; switch to code (ROM) section

;; Place declarations and references for variables here.

;; Place definitions for peripheral registers here (base 
;; addresses, register offsets, and field constants).  Follow the 
;; example for the SYSCTL RCGCCPIO register.

        .align  4                       ; force word alignment
SYSCTL:                 .word   0x400fe000
SYSCTL_RCGCGPIO         .equ    0x608
SYSCTL_RCGCGPIO_PORTL   .equ    (1<<10)
GPIO_PORTL:     .word   0x40062000
GPIO_DIR       .equ    0x400
GPIO_AFSEL     .equ    0x420
GPIO_ODR       .equ    0x50C
GPIO_PUR       .equ    0x510
GPIO_DEN       .equ    0x51C
GPIO_AMSEL     .equ    0x528
GPIO_PCTL      .equ    0x52C
SYSCTL_PRGPIO  .equ    0xA08
GPIO_PDR       .equ    0x514

        .align  4                       ; force word alignment
;; Place your code between these comments
initSwitches: .asmfunc

    ; Enable the Port L clock.
    LDR     R0, SYSCTL
    LDR     R1, [R0, #SYSCTL_RCGCGPIO]
    ORR     R1, R1, #SYSCTL_RCGCGPIO_PORTL
    STR     R1, [R0, #SYSCTL_RCGCGPIO]

wait_portl:
    LDR     R1, [R0, #SYSCTL_PRGPIO]
    TST     R1, #SYSCTL_RCGCGPIO_PORTL
    BEQ     wait_portl

    LDR     R0, GPIO_PORTL

    ; Disable digital operation during configuration.
    LDR     R1, [R0, #GPIO_DEN]
    BIC     R1, R1, #0x0F
    STR     R1, [R0, #GPIO_DEN]

    ; Select GPIO operation for PL0-PL3.
    LDR     R1, [R0, #GPIO_AFSEL]
    BIC     R1, R1, #0x0F
    STR     R1, [R0, #GPIO_AFSEL]

    ; Disable analog operation for PL0-PL3.
    LDR     R1, [R0, #GPIO_AMSEL]
    BIC     R1, R1, #0x0F
    STR     R1, [R0, #GPIO_AMSEL]

    ; Clear the four pin-control fields for PL0-PL3.
    LDR     R1, [R0, #GPIO_PCTL]
    BFC     R1, #0, #16
    STR     R1, [R0, #GPIO_PCTL]

    ; PL0 = input; PL1-PL3 = outputs.
    LDR     R1, [R0, #GPIO_DIR]
    BIC     R1, R1, #0x01
    ORR     R1, R1, #0x0E
    STR     R1, [R0, #GPIO_DIR]

    ; Enable open-drain operation on PL1-PL3.
    LDR     R1, [R0, #GPIO_ODR]
    BIC     R1, R1, #0x01
    ORR     R1, R1, #0x0E
    STR     R1, [R0, #GPIO_ODR]

    ; Disable pull-downs on PL0-PL3.
    LDR     R1, [R0, #GPIO_PDR]
    BIC     R1, R1, #0x0F
    STR     R1, [R0, #GPIO_PDR]

    ; Enable a pull-up on PL0 only.
    LDR     R1, [R0, #GPIO_PUR]
    BIC     R1, R1, #0x0F
    ORR     R1, R1, #0x01
    STR     R1, [R0, #GPIO_PUR]

    ; Start scanning with PL3 low, PL2 and PL1 released.
    ; Masked DATA offset = 0x0E << 2 = 0x38.
    MOVS    R1, #0x06
    STR     R1, [R0, #0x38]

    ; Enable digital operation on PL0-PL3.
    LDR     R1, [R0, #GPIO_DEN]
    ORR     R1, R1, #0x0F
    STR     R1, [R0, #GPIO_DEN]

    BX      LR

    .endasmfunc

;; Place your code between these comments

        .data                           ; switch to data (RAM) section
        .align  4                       ; force word alignment

;; Place any variable store in RAM here
        .end
