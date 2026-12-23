// requested: func_parent_iterator_set
// resolved: func_parent_iterator_set @ 1002239e0


ulonglong func_parent_iterator_set(longlong *param_1,longlong param_2)

{
  uint uVar1;
  longlong lVar2;
  ulonglong uVar3;
  
                    /* 0x2239e0  507  func_parent_iterator_set */
  lVar2 = *(longlong *)(uRam0000000101fddb40 + 0x668);
  uVar3 = uRam0000000101fddb40;
  if (param_1 != (longlong *)0x0) {
    if (*param_1 != 0) {
      FUN_10013bc10(lVar2 + 0x588);
    }
    if (param_2 != 0) {
      FUN_10013af10(lVar2 + 0x588,param_2);
    }
    *param_1 = param_2;
    uVar3 = FUN_10021f490(lVar2,param_2);
    lVar2 = *param_1;
    *(undefined4 *)(param_1 + 1) = 0;
    if (lVar2 != 0) {
      uVar1 = *(uint *)(lVar2 + 0x10);
      uVar3 = (ulonglong)uVar1;
      if (((uVar1 >> 0xf & 1) != 0) && (0 < *(int *)(lVar2 + 0x20))) {
        return CONCAT71((uint7)(uint3)(uVar1 >> 8),1);
      }
    }
  }
  return uVar3 & 0xffffffffffffff00;
}

