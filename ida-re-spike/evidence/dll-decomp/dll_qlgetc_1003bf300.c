// requested: qlgetc
// resolved: qlgetc @ 1003bf300


ulonglong qlgetc(int *param_1)

{
  longlong lVar1;
  byte abStackX_8 [32];
  
                    /* 0x3bf300  1385  qlgetc */
  if (param_1 != (int *)0x0) {
    if (*param_1 < 2) {
      lVar1 = qfread(*(undefined8 *)(param_1 + 2),abStackX_8,1);
    }
    else {
      lVar1 = FUN_1003bed90();
    }
    if (lVar1 == 1) {
      return (ulonglong)abStackX_8[0];
    }
  }
  return 0xffffffff;
}

