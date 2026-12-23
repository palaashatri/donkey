// requested: get_group_selector
// resolved: get_group_selector @ 10017ab00


longlong get_group_selector(longlong param_1)

{
  longlong lVar1;
  uint uVar2;
  longlong *plVar3;
  
                    /* 0x17ab00  641  get_group_selector */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x648);
  uVar2 = 0;
  if (*(uint *)(lVar1 + 0x88) != 0) {
    plVar3 = (longlong *)(lVar1 + 8);
    do {
      if (*plVar3 == param_1) {
        return *(longlong *)(lVar1 + 0x10 + (longlong)(int)(uVar2 * 2) * 8);
      }
      uVar2 = uVar2 + 1;
      plVar3 = plVar3 + 2;
    } while (uVar2 < *(uint *)(lVar1 + 0x88));
  }
  return param_1;
}

