.data
.text
.globl main
main:
    addi $s0, $zero, 0 #initialize previous to 0, store in s0


check_if_previous:
    # Check if there is something to read from the keyboard
    addi $t1,$0, -240
    lw $t0, 0($t1) 
    beq $t0, $zero, check_if_previous
    # === syscall 12: Read first integer or '_' ===
    addi $v0, $zero, 12
    syscall
    add $t9, $v0, $zero     # t9 = first char

    addi $t0, $s0, 0        # Default first number = prev result
    addi $t3, $zero, 95     # ASCII '_'
    beq $t9, $t3, get_to_op   # if '_', skip reading number


first_int:
    # addi $t3, $zero, 10     # ASCII '\n' → exit
    # beq $t9, $t3, end

    # First char wasn't '_', so it's start of a number — push back
    # syscall 5 to read full integer
    addi $v0, $zero, 5
    syscall
    add $t0, $v0, $zero
    j read_op

get_to_op:
    #Tell keyboard to go to next character
    addi $t5,$0, -240
    addi $t6,$0, 1
    sw $t6, 0($t5)
    j read_op

read_op:
    # === syscall 12: Read operator ===
    addi $v0, $zero, 12
    syscall
    add $t1, $v0, $zero
    #Tell keyboard to go to next character
    addi $t5,$0, -240
    addi $t6,$0, 1
    sw $t6, 0($t5)

    # addi $t3, $zero, 10     # ASCII '\n' → exit
    # beq $t1, $t3, end

second_int:
    # === syscall 12: Read second integer or '_' ===
    addi $v0, $zero, 12
    syscall
    add $t9, $v0, $zero     # t9 = first char

    addi $t2, $s0, 0        # Default second number = prev result
    addi $t8, $zero, 95     # ASCII '_'
    beq $t9, $t8, get_to_math   # if '_', skip reading number
    
    # === syscall 5: Read second integer ===
    addi $v0, $zero, 5
    syscall
    add $t2, $v0, $zero
    j check_op

get_to_math:
    #Tell keyboard to go to next character
    addi $t5,$0, -240
    addi $t6,$0, 1
    sw $t6, 0($t5)
    j check_op
    
check_op:
    addi $t3, $zero, 43     # '+'
    beq $t1, $t3, do_add

    addi $t3, $zero, 45     # '-'
    beq $t1, $t3, do_sub

    addi $t3, $zero, 42     # '*'
    beq $t1, $t3, do_mult

    addi $t3, $zero, 47     # '/'
    beq $t1, $t3, do_div

    j check_if_previous                  # Unknown operator → restart

do_add:
    add $t4, $t0, $t2
    j save_result

do_sub:
    sub $t4, $t0, $t2
    j save_result

do_mult:
    mult $t0, $t2
    mflo $t4
    j save_result

do_div:
    div $t0, $t2
    mflo $t4

save_result:        
    add $s0, $t4, $zero     # Save result as previous

    # Print result
    add $a0, $t4, $zero
    addi $v0, $zero, 1
    syscall

    # Print newline
    addi $a0, $zero, 10
    addi $v0, $zero, 11
    syscall
    j check_if_previous

end:
    addi $v0, 0, 10
    syscall