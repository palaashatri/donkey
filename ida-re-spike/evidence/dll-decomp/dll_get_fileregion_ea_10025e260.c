// requested: get_fileregion_ea
// resolved: get_fileregion_ea @ 10025e260


longlong get_fileregion_ea(longlong param_1)

{
  longlong lVar1;
  longlong lVar2;
  int iVar3;
  int iVar4;
  longlong *plVar5;
  int iVar6;
  longlong lVar7;
  
                    /* 0x25e260  605  get_fileregion_ea */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  iVar3 = func_0x00010013ae90(lVar1 + 0x940);
  iVar6 = 0;
  if (0 < iVar3) {
    do {
      plVar5 = (longlong *)FUN_10013aea0(lVar1 + 0x940,iVar6);
      iVar4 = nbits(*plVar5);
      lVar2 = plVar5[2];
      if (lVar2 <= param_1) {
        lVar7 = (longlong)((int)(iVar4 + 7 + (iVar4 + 7 >> 0x1f & 7U)) >> 3);
        if (param_1 < (plVar5[1] - *plVar5) * lVar7 + lVar2) {
          return (param_1 - lVar2) / lVar7 + *plVar5;
        }
      }
      iVar6 = iVar6 + 1;
    } while (iVar6 < iVar3);
  }
  return -1;
}

