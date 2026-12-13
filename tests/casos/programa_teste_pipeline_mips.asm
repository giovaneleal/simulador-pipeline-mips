.text
.globl main
main:
I1:  SW  $t8, 0($s0)
I2:  ADD $t0, $t1, $t2
I3:  SUB $s1, $s2, $s3
I4:  ADD $t9, $s4, $s5
I5:  SUB $t6, $t9, $t7
I6:  LW  $t5, 4($s0)
I7:  ADD $t7, $t5, $t8
I8:  BEQ $zero, $zero, ALVO # salta p I11 (ind 10) e descarta I9 e I10
I9:  ADD $s4, $s5, $s6
I10: SUB $s7, $s4, $s5
ALVO:
I11: ADD $a0, $a1, $a2