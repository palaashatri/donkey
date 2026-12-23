// requested: get_nlist_idx
// resolved: get_nlist_idx @ 10014dc00


longlong get_nlist_idx(ulonglong param_1)

{
  longlong lVar1;
  longlong lVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  longlong lVar5;
  
                    /* 0x14dc00  718  get_nlist_idx */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x6a0);
  FUN_10014c2c0(lVar1);
  lVar2 = *(longlong *)(lVar1 + 0x2a0);
  uVar3 = *(longlong *)(lVar1 + 0x2a8) - lVar2 >> 2;
  lVar5 = lVar2;
  if (0 < (longlong)uVar3) {
    do {
      uVar4 = uVar3 >> 1;
      if (*(ulonglong *)(*(longlong *)(lVar1 + 0x70) + (ulonglong)*(uint *)(lVar5 + uVar4 * 4) * 8)
          < param_1) {
        lVar5 = lVar5 + uVar4 * 4 + 4;
        uVar4 = uVar3 + (-1 - uVar4);
      }
      uVar3 = uVar4;
    } while (0 < (longlong)uVar4);
  }
  return lVar5 - lVar2 >> 2;
}

