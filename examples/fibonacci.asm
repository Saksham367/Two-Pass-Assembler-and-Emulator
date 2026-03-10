; CS2206 - Algorithm 2: Fibonacci Sequence
; Author: Saksham Agarwal (2401CS90)
; Purpose: Iteratively calculates the Nth Fibonacci number.

ldc 0x1000
a2sp          ; Initialize Stack Pointer to 0x1000
call fib
HALT

fib:
stl 4       ; Save return address (A) to SP[4]

ldc n
ldnl 0
stl 0       ; SP[0] = n (Loop Counter)

ldc 0
stl 1       ; SP[1] = a (Fib 0)

ldc 1
stl 2       ; SP[2] = b (Fib 1)


fib_loop:
ldl 0
brz fib_done ; If n == 0, calculation finished

; Calculate temp = a + b
ldl 1
ldl 2
add
stl 3       ; SP[3] = temp

ldl 2
stl 1       ; a = b

ldl 3
stl 2       ; b = temp

ldl 0
adc -1
stl 0       ; n--
br fib_loop


fib_done:
; Store final result 'a' into the 'result' memory location
; stnl requires: A = Target Address, B = Value to store
ldl 1       ; A = value of 'a'
ldc result  ; B = value of 'a', A = address of 'result'
stnl 0

ldl 4       ; Restore return address into A
return


; --- Data Section ---
n:      data 8  ; Find the 8th Fibonacci number (Result: 21 / 0x15)
result: data 0  ; Memory to hold the final answer