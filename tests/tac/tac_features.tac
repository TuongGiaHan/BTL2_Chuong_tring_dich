# Three-Address Code (TAC) - Quadruple-based
# Internal variable IDs and types (same-name variables have distinct IDs):
# v1 : x (int)
# v2 : x (bool)
# v3 : i (int)
# Quadruple convention: (op, arg1, arg2, result); result types are retained internally.
  v1 = 0
  v2 = 1
  print v2
  t1 = v1 == 0
  ifFalse t1 goto L0
  v1 = 1
  goto L1
L0:
  v1 = 2
L1:
L2:
  t2 = v1 + 1
  v1 = t2
  t3 = v1 < 4
  if t3 goto L2
L3:
  v3 = 0
L4:
  t4 = v3 < 3
  ifFalse t4 goto L5
  print v3
  t5 = v3 + 1
  v3 = t5
  goto L4
L5:
  print v1
