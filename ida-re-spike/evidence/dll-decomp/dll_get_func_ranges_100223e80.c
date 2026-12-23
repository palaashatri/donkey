// requested: get_func_ranges
// resolved: get_func_ranges @ 100223e80


ulonglong get_func_ranges(longlong *param_1,longlong param_2)

{
  char cVar1;
  longlong lVar2;
  ulonglong uVar3;
  int iVar4;
  
                    /* 0x223e80  640  get_func_ranges */
  cVar1 = FUN_10021f660(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_2,1);
  if (param_1 != (longlong *)0x0) {
    if (cVar1 == '\0') {
      return 0xffffffffffffffff;
    }
    rangeset_t_add(param_1,param_2);
    iVar4 = 0;
    if (0 < *(int *)(param_2 + 0x80)) {
      do {
        rangeset_t_add(param_1,(longlong)iVar4 * 0x10 + *(longlong *)(param_2 + 0x88));
        iVar4 = iVar4 + 1;
      } while (iVar4 < *(int *)(param_2 + 0x80));
    }
    return *(ulonglong *)(*param_1 + -8 + param_1[1] * 0x10);
  }
  if (cVar1 == '\0') {
    return 0xffffffffffffffff;
  }
  lVar2 = (longlong)*(int *)(param_2 + 0x80);
  uVar3 = *(ulonglong *)(param_2 + 8);
  if ((lVar2 != 0) && (uVar3 < *(ulonglong *)(*(longlong *)(param_2 + 0x88) + -8 + lVar2 * 0x10))) {
    uVar3 = *(ulonglong *)(*(longlong *)(param_2 + 0x88) + -8 + lVar2 * 0x10);
  }
  return uVar3;
}

