// requested: get_type_ordinal
// resolved: get_type_ordinal @ 100285750


ulonglong get_type_ordinal(longlong param_1,char *param_2)

{
  int iVar1;
  uint uVar2;
  longlong lVar3;
  int *piVar4;
  
                    /* 0x285750  826  get_type_ordinal */
  if (param_1 == 0) {
    param_1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 8);
  }
  if (((param_2 == (char *)0x0) || (*param_2 == '\0')) || (param_1 == 0)) {
    return 0;
  }
  uVar2 = func_0x000100260680(*(longlong *)(lRam0000000101fddb40 + 0x668),param_1);
  if (uVar2 == 0) {
    if (*(longlong *)(param_1 + 0x40) != 0) {
      piVar4 = (int *)FUN_10027b590(*(longlong *)(param_1 + 0x40),param_2,3);
      if (piVar4 != (int *)0x0) {
        iVar1 = *piVar4;
        lVar3 = func_0x0001015f0dd2(piVar4 + 1,0);
        if (iVar1 < 0) {
          return *(ulonglong *)(lVar3 + 1);
        }
        return (longlong)*(int *)(lVar3 + 1);
      }
    }
  }
  else {
    lVar3 = FUN_10027c2d0(param_1,uVar2);
    if (lVar3 != 0) {
      func_0x0001015f0dd2(lVar3 + 4,0);
      return (ulonglong)uVar2;
    }
  }
  return 0;
}

