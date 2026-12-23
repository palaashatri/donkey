// requested: get_frame_size
// resolved: get_frame_size @ 100256d00


longlong get_frame_size(longlong param_1)

{
  char cVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  int aiStackX_8 [2];
  
                    /* 0x256d00  629  get_frame_size */
  if (param_1 == 0) {
    return 0;
  }
  lVar4 = (ulonglong)*(ushort *)(param_1 + 0x28) + *(longlong *)(param_1 + 0x30) +
          *(longlong *)(param_1 + 0x20);
  lVar3 = FUN_10004bce0(0x3c,aiStackX_8,param_1);
  if (lVar3 < 1) {
    cVar1 = get_func_bitness(param_1);
    iVar2 = 1 << (cVar1 + 4U & 0x1f);
    return ((int)(iVar2 + (iVar2 >> 0x1f & 7U)) >> 3) + lVar4;
  }
  return aiStackX_8[0] + lVar4;
}

