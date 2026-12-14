.text
.globl main
main:
I1: LW  $t0, 0($sp)
I2: ADD $t1, $t2, $t3
I3: SUB $t4, $t0, $t1     # RAW com I2 ($t1)
I4: ADD $t5, $t6, $t7
I5: SW  $t4, 4($sp)       # RAW com I3 ($t4), com I4 no meio
I6: BEQ $zero, $zero, FIM # desvio sempre tomado
I7: SUB $s0, $s1, $s2     # descartada
I8: ADD $s3, $s4, $s5     # descartada
FIM:
I9: ADD $a0, $a1, $a2
I10: SUB $a3, $a0, $t5    # RAW com I9 ($a0)