// requested: func_tail_iterator_set_ea
// resolved: func_tail_iterator_set_ea @ 100223ba0


ulonglong func_tail_iterator_set_ea(longlong *param_1,ulonglong param_2)

{
  int iVar1;
  ulonglong *puVar2;
  longlong lVar3;
  ulonglong *puVar4;
  
                    /* 0x223ba0  509  func_tail_iterator_set_ea */
  if (param_1 == (longlong *)0x0) {
    return uRam0000000101fddb40 & 0xffffffffffffff00;
  }
  puVar2 = (ulonglong *)*param_1;
  if (puVar2 == (ulonglong *)0x0) {
    puVar4 = (ulonglong *)(param_1 + 2);
  }
  else {
    iVar1 = (int)param_1[1];
    if ((iVar1 < 0) || ((int)puVar2[0x10] <= iVar1)) {
      puVar4 = puVar2;
    }
    else {
      puVar4 = (ulonglong *)((longlong)iVar1 * 0x10 + puVar2[0x11]);
    }
  }
  if ((*puVar4 <= param_2) && (param_2 < puVar4[1])) {
code_r0x000100223c51:
    return CONCAT71((int7)((ulonglong)puVar4 >> 8),1);
  }
  if (puVar2 != (ulonglong *)0x0) {
    if ((*puVar2 <= param_2) && (param_2 < puVar2[1])) {
      *(undefined4 *)(param_1 + 1) = 0xffffffff;
      return CONCAT71((int7)((ulonglong)puVar4 >> 8),1);
    }
    lVar3 = FUN_10021a110(*(undefined8 *)(uRam0000000101fddb40 + 0x668),puVar2,param_2);
    puVar4 = (ulonglong *)0x0;
    if (lVar3 != 0) {
      puVar4 = (ulonglong *)((longlong)(lVar3 - puVar2[0x11]) >> 4);
      *(int *)(param_1 + 1) = (int)puVar4;
      goto code_r0x000100223c51;
    }
  }
  return (ulonglong)puVar4 & 0xffffffffffffff00;
}

