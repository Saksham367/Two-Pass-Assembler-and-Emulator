; CS2206 - Algorithm 3: Linear Search
; Author: Saksham Agarwal (2401CS90)
; Purpose: Searches an array for a specific target. Returns index or -1.

ldc 0x1000
a2sp          ; Initialize Stack Pointer
call search
HALT

search:
stl 3       ; Save return address (from A) to stack slot 3

ldc 0
stl 0       ; SP[0] = index counter (starts at 0)

ldc count
ldnl 0
stl 1       ; SP[1] = array size


search_loop:
ldl 1
ldl 0
sub         ; A = size - index
brz not_found ; If 0, we reached the end of the array

; Calculate address of array[index] and load value
ldc array
ldl 0
add         ; A = address of array + index
ldnl 0      ; A = value at array[index]
stl 2       ; SP[2] = current element value

; Compare current element with target
ldc target
ldnl 0      ; A = value of target
ldl 2       ; B = target value, A = current element value
sub         ; A = target - current_element
brz found   ; If difference is zero, they are equal!

; If not found, increment index and loop
ldl 0
adc 1
stl 0       ; index++
br search_loop


found:
; stnl requires: A = Base Address, B = Value to store
ldl 0       ; A = current index
ldc result  ; B = index, A = address of 'result'
stnl 0      ; memory[result] = index

ldl 3       ; Restore return address to register A
return


not_found:
ldc -1      ; A = -1
ldc result  ; B = -1, A = address of 'result'
stnl 0      ; memory[result] = -1

ldl 3       ; Restore return address to register A
return


; --- Data Section ---
target: data 7  ; The number we are searching for
count:  data 5  ; Total elements in array
array:  data 2
data 4
data 7
data 1
data 9
result: data 0  ; Final index location (-1 if not found)