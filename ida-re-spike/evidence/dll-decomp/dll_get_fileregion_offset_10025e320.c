// requested: get_fileregion_offset
// resolved: get_fileregion_offset @ 10025e320


longlong get_fileregion_offset(longlong param_1)

{
  longlong lVar1;
  int iVar2;
  longlong *plVar3;
  
                    /* 0x25e320  606  get_fileregion_offset */
  plVar3 = (longlong *)FUN_10013ab00(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x940,param_1);
  if (plVar3 == (longlong *)0x0) {
    return -1;
  }
  lVar1 = *plVar3;
  iVar2 = nbits(param_1);
  return plVar3[2] +
         (longlong)((int)(iVar2 + 7 + (iVar2 + 7 >> 0x1f & 7U)) >> 3) * (param_1 - lVar1);
}

