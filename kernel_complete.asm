#This is starter code, so that you know the basic format of this file.
#Use _ in your system labels to decrease the chance that labels in the "main"
#program will conflict

.data
.text
_syscallStart_:
reg_save:
    addi $sp, $sp, -64   #allocating memory
    sw $t0, 0($sp)
    sw $t1, 4($sp)
    sw $t2, 8($sp)
    sw $t3, 12($sp)
    sw $t4, 16($sp)
    sw $t5, 20($sp)
    sw $t6, 24($sp)
    sw $t7, 28($sp)
    sw $t8, 32($sp)
         #all t registers
    sw $s0, 36($sp)
    sw $s1, 40($sp)
    sw $s2, 44($sp)
    sw $s3, 48($sp)
    sw $s4, 52($sp)
    sw $s5, 56($sp)
    sw $s6, 60($sp)
    sw $s7, 64($sp)

    beq $v0, $0, _syscall0 #jump to syscall 0
    addi $k1, $0, 1
    beq $v0, $k1, _syscall1 #jump to syscall 1
    addi $k1, $0, 5
    beq $v0, $k1, _syscall5 #jump to syscall 5
    addi $k1, $0, 9
    beq $v0, $k1, _syscall9 #jump to syscall 9
    addi $k1, $0, 10
    beq $v0, $k1, _syscall10 #jump to syscall 10
    addi $k1, $0, 11
    beq $v0, $k1, _syscall11 #jump to syscall 11
    addi $k1, $0, 12
    beq $v0, $k1, _syscall12 #jump to syscall 12    

    # Add branches to any syscalls required for your stars.
    addi $k1, $0, 15
    beq $v0, $k1, _syscall15 #jump to syscall 15, the Music Controller

    #Error state - this should never happen - treat it like an end program
    j _syscall10

#Do init stuff
_syscall0:
    # Initialization goes here
    addi $sp, $0, -4096
    
    # Initialize the heap pointer
    la $k1, _END_OF_STATIC_MEMORY_
    sw $k1, -4092($0)
    j _syscallEnd_

#Print Integer
_syscall1:
    addi $t3, $0, 48     #Ascii code for 0
    addi $t1, $0, -256
    addi $t2, $0, 10
    addi $t6, $sp, 0
    
   start:
        div $a0, $t2                 #dividing by 10
        mflo $t4                      #quotient
        mfhi $t5                      #remainder

        add $t5, $t5, $t3       #ascii number
        addi $sp, $sp, -4      #allocating space
        sw $t5, 0($sp)
        add $a0, $t4, $0
        beq $t4, $0, stack
        j start
    stack:
        beq $sp, $t6, end_write
        lw $t5, 0($sp)
        sw $t5, 0($t1)
        addi $sp, $sp, 4
        j stack

    end_write:

        j reg_load 

#Read Integer
_syscall5:
    addi $t3, $0, 48     #Ascii code for 0
    addi $v0, $0, 0
    addi $t4, $0, 10      # t4 is for enter
    addi $t5, $0, 45       #t4 is negative
        

    loop:
        # Load keyboard status
        addi $t1,$0, -240
        lw $t0, 0($t1) 
        beq $t0, $zero, loop # If no keypress, loop

        # Load the actual key value
        addi $t1,$0, -236
        lw $t2, 0($t1)
        beq $t2, $t5, negative
        bne $t2, $t4, add
        addi $t6, $0, 1
        beq $t5, $t6, is_neg
        #Tell keyboard to go to next character
        addi $t1,$0, -240
        addi $t2,$0, 1
        sw $t2, 0($t1)
        j reg_load
    is_neg:
        sub $v0, $0, $v0
        jr $k0
    negative:
        addi $t5, $0, 1
        #Tell keyboard to go to next character
        addi $t1,$0, -240
        addi $t2,$0, 1
        sw $t2, 0($t1)
        j loop  
    add:
        mult $v0, $t4                 #multiplying my 10
        mflo $t7
        mfhi $t8
        sll $t8, $t8, 16
        add $v0, $t7, $t8

        sub $t2, $t2, $t3    actual number
        # Write character to v0
        add $v0, $v0, $t2

        #Tell keyboard to go to next character
        addi $t1,$0, -240
        addi $t2,$0, 1
        sw $t2, 0($t1)
        j loop
 
#Heap allocation
_syscall9:
    # Heap allocation code goes here
    # Heap pointer stored at 0x3FFF004 / -4092
    lw $v0, -4092($0)
    add $t0, $v0, $a0
    sw $t0, -4092($0) 
    
    j reg_load


#"End" the program
_syscall10:
    j _syscall10

#print character
_syscall11:
    addi $t1, $0, -256
    sw $a0, 0($t1)
    j reg_load

#read character
_syscall12:
    loop_char:
        # Load keyboard status
        addi $t1,$0, -240
        lw $t0, 0($t1) 
        beq $t0, $zero, loop_char # If no keypress, loop

        # Load the actual key value
        addi $t1,$0, -236
        lw $t2, 0($t1) 

        # Tell keyboard to go to next character
        addi $t5,$0, -240
        addi $t6,$0, 1
        sw $t6, 0($t5)

        # Write character to v0
        addi $v0, $t2, 0
        j reg_load

#play
_syscall15:
    # t0 - address for notes1
    # t1 - address for duration1
    # t2 - address for notes2
    # t3 - address for duration2
    
   
    # Set volume
    addi $t0, $zero, 100
    sw $t0, -108($0)
    addi $t0, $zero, 50
    sw $t0, -92($0)

    # Load all the static labels
    addi $t0, $a0, 0
    addi $t1, $a1, 0
    addi $t2, $a2, 0
    addi $t3, $a3, 0

    # Get Note and Load frequencies
    lw $t9, 0($t0)
    sw $t9, -112($0) #Freq 1 - notes1
    lw $t9, 0($t2)
    sw $t9, -100($0) #Freq 2 - notes2

    # Get first duration of each
    lw $t7, 0($t1)
    lw $t8, 0($t3)

    # Enable sound to start
    sw $0, -104($0)
    sw $0, -96($0)

    LoopNotesOne:
        beq $t7, $0, ChangeOne
        addi $t7, $t7, -10000      # decrement t7

    LoopNotesTwo:
        beq $t8, $0, ChangeTwo
        addi $t8, $t8, -10000      # decrement t8
        j LoopNotesOne          # Go back to first note

    ChangeOne:
        # Get next note address
        addi $t0, $t0, 4
        # Get next duration
        addi $t1, $t1, 4
        lw $t7, 0($t1)

        # Turn off and loop to make the effect of changing and not slurring notes
        sw $0, -104($0)
        
        # Check if the next note freq = 10, which means its time to stop
        addi $t5, $0, 10
        lw $t6, 0($t0)
        beq $t5, $t6, EndMusic

        # Set next note freq and enable sound
        lw $t9, 0($t0)      # Load the actual frequency value
        sw $t9, -112($0)    # Save frequency into sound output (Freq1)
        sw $0, -104($0)

        # Jump to check note 2
        j LoopNotesTwo

    ChangeTwo:
        # Get next note address
        addi $t2, $t2, 4
        # Get next duration
        addi $t3, $t3, 4
        lw $t8, 0($t3)       
        
        # Turn off and loop to make the effect of changing and not slurring notes
        sw $0, -96($0)
            
        # Set next note freq and enable sound
        lw $t9, 0($t2)      # Load actual frequency
        sw $t9, -100($0)    # Save it into Freq2
        sw $0, -96($0)

        # Jump to check note 1
        j LoopNotesOne

    EndMusic:
        # Turn sound off
        sw $0, -104($0)
        sw $0, -96($0)

        # Jump to reg load to end syscall
        j reg_load

#extra challenge syscalls go here?
reg_load:
    
    lw $t0, 0($sp)
    lw $t1, 4($sp)
    lw $t2, 8($sp)
    lw $t3, 12($sp)
    lw $t4, 16($sp)
    lw $t5, 20($sp)
    lw $t6, 24($sp)
    lw $t7, 28($sp)
    lw $t8, 32($sp)
         #all t registers
    lw $s0, 36($sp)
    lw $s1, 40($sp)
    lw $s2, 44($sp)
    lw $s3, 48($sp)
    lw $s4, 52($sp)
    lw $s5, 56($sp)
    lw $s6, 60($sp)
    lw $s7, 64($sp)

    addi $sp, $sp, 64   #deallocating memory
    jr $k0

_syscallEnd_: