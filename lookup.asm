    .global lookup
    .thumb
    .text
    .align 4

; Parameters:
; R0 = row index
; R1 = column index
; R2 = size (number of rows and columns)
; R3 = address of table
; Return: R0 = table value, or 0xFF if invalid

lookup: .asmfunc

    CMP     R0, R2          ; Check row >= size
    BHS     lookup_invalid

    CMP     R1, R2          ; Check column >= size
    BHS     lookup_invalid

    MUL     R0, R0, R2      ; Offset = row * size
    ADD     R0, R0, R1      ; Offset += column
    LDRB    R0, [R3, R0]    ; Read one unsigned byte
    BX      LR             ; Return to C

lookup_invalid:
    MOVS    R0, #0xFF       ; Invalid index
    BX      LR

    .endasmfunc
    .end
