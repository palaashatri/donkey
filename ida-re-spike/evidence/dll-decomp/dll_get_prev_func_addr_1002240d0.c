// requested: get_prev_func_addr
// resolved: get_prev_func_addr @ 1002240d0


ulonglong get_prev_func_addr(longlong param_1,ulonglong param_2)

{
  ulonglong *puVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  ulonglong *puStack_28;
  int iStack_20;
  
                    /* 0x2240d0  749  get_prev_func_addr */
  if ((param_1 == 0) || (param_2 == 0)) {
    return 0xffffffffffffffff;
  }
  uVar3 = 0xffffffffffffffff;
  FUN_100048a40(&puStack_28,param_1,0xffffffffffffffff);
  iStack_20 = -1;
  if (puStack_28 == (ulonglong *)0x0) {
code_r0x00010022416b:
    if (puStack_28 != (ulonglong *)0x0) {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588);
    }
    return uVar3;
  }
  do {
    if ((iStack_20 < 0) || ((int)puStack_28[0x10] <= iStack_20)) {
      puVar1 = puStack_28;
    }
    else {
      puVar1 = (ulonglong *)((longlong)iStack_20 * 0x10 + puStack_28[0x11]);
    }
    if (*puVar1 < param_2) {
      if (param_2 < puVar1[1]) {
        uVar3 = param_2 - 1;
        goto code_r0x00010022416b;
      }
      uVar2 = puVar1[1] - 1;
      if ((uVar3 == 0xffffffffffffffff) || (uVar3 < uVar2)) {
        uVar3 = uVar2;
      }
    }
    if ((int)puStack_28[0x10] <= iStack_20 + 1) goto code_r0x00010022416b;
    iStack_20 = iStack_20 + 1;
  } while( true );
}

