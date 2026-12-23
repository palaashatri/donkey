// requested: calc_max_align
// resolved: calc_max_align @ 10007b650


int calc_max_align(longlong param_1)

{
  int iVar1;
  longlong *plVar2;
  longlong lVar3;
  ulonglong uVar4;
  
                    /* 0x7b650  134  calc_max_align */
  plVar2 = (longlong *)
           FUN_10013ab00(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x538,param_1 + -1);
  if ((plVar2 != (longlong *)0x0) && (*plVar2 != param_1)) {
    lVar3 = get_segm_base(plVar2);
    uVar4 = param_1 - lVar3;
    if (uVar4 == 0) {
      return 0x20;
    }
    iVar1 = 0;
    if ((uVar4 & 1) == 0) {
      do {
        iVar1 = iVar1 + 1;
        uVar4 = uVar4 >> 1;
      } while ((uVar4 & 1) == 0);
      return iVar1;
    }
  }
  return 0;
}

