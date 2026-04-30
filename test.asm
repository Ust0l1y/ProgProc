SET R2, msg ; R2 = address of the beginning of the greeting string
SET R1, 1 ; R1 = increment constant
loop: LD R0, R2 ; Load the current character from memory into R0
JZ R0, input ; If R0 == 0 (end of line), go to input
OUT R0 ; Print the character to the console
ADD R2, R1 ; Move the R2 pointer to the next byte
JMP loop ; Repeat the output loop

input: SET R3, 0x0A ; R3 = newline character
OUT R3 ; Print a new line
SET R3, 0x3E ; R3 = prompt character
OUT R3 ; Output
IN R0 ; Wait for the user to enter a character into R0

; Check for the 'q' command (exit)
SET R3, 0x71 ; R3 = character code 'q'
PUSH R0 ; Store the input character onto the stack
SUB R0, R3 ; Subtract 'q' from the input. If the input was 'q', R0 will become 0
JZ R0, exit ; If R0 == 0, terminate the program
POP R0 ; If not 'q', return the original character from the stack to R0

; Test the 'v' command (version)
SET R3, 0x76 ; R3 = character code 'v'
PUSH R0 ; Store the character onto the stack again
SUB R0, R3 ; Subtract 'v'. If the input was 'v', R0 will become 0
JZ R0, v_cmd ; If R0 == 0, go to the greeting message again
POP R0 ; Return the original character

OUT R0 ; If not 'q' or 'v', simply print the character
JMP input ; Return to waiting for input

v_cmd: POP R0 ; Clear the stack of the saved character [cite: 6]
JMP loop ; Jump to the beginning to print the version (msg line) [cite: 5]

exit: HLT ; Stop the processor [cite: 6]

msg: DB "NanOS v0.1 Loaded, q-exit, v-ver" ; These lines [cite: 5]