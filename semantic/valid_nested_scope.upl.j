.class public UPLProgram
.super java/lang/Object

.method public static main([Ljava/lang/String;)V
  .limit stack 64
  .limit locals 3
  iconst_0
  istore 1
  iconst_0
  istore 2
  ldc 10
  istore 1
  ldc 1
  istore 2
  getstatic java/lang/System/out Ljava/io/PrintStream;
  ldc 1
  invokevirtual java/io/PrintStream/println(I)V
  getstatic java/lang/System/out Ljava/io/PrintStream;
  ldc 10
  invokevirtual java/io/PrintStream/println(I)V
  return
.end method
