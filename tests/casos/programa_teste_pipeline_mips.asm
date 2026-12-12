# Caso de referência inicial para a integração dos módulos.
addi $t0, $zero, 5
addi $t1, $zero, 3
add  $t2, $t0, $t1
sw   $t2, 0($zero)
lw   $t3, 0($zero)
