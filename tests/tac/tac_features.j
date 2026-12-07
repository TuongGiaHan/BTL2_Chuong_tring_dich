.class public tac_features
.super java/lang/Object

.method public static main([Ljava/lang/String;)V
  .limit stack 64
  .limit locals 9
  iconst_0
  istore 1
  iconst_0
  istore 2
  iconst_0
  istore 3
  ldc 0
  istore 1
  ldc 1
  istore 2
  getstatic java/lang/System/out Ljava/io/PrintStream;
  ldc 1
  invokevirtual java/io/PrintStream/println(I)V
  ldc 1
  istore 4
  ldc 1
  ifeq TAC_L0
  ldc 1
  istore 1
  goto TAC_L1
TAC_L0:
  ldc 2
  istore 1
TAC_L1:
TAC_L2:
  iload 1
  ldc 1
  iadd
  istore 5
  iload 5
  istore 1
  iload 1
  ldc 4
  if_icmplt TAC_CMP_TRUE_3
  iconst_0
  istore 6
  goto TAC_CMP_END_3
TAC_CMP_TRUE_3:
  iconst_1
  istore 6
TAC_CMP_END_3:
  iload 6
  ifne TAC_L2
TAC_L3:
  ldc 0
  istore 3
TAC_L4:
  iload 3
  ldc 3
  if_icmplt TAC_CMP_TRUE_4
  iconst_0
  istore 7
  goto TAC_CMP_END_4
TAC_CMP_TRUE_4:
  iconst_1
  istore 7
TAC_CMP_END_4:
  iload 7
  ifeq TAC_L5
  getstatic java/lang/System/out Ljava/io/PrintStream;
  iload 3
  invokevirtual java/io/PrintStream/println(I)V
  iload 3
  ldc 1
  iadd
  istore 8
  iload 8
  istore 3
  goto TAC_L4
TAC_L5:
  getstatic java/lang/System/out Ljava/io/PrintStream;
  iload 1
  invokevirtual java/io/PrintStream/println(I)V
  return
.end method
