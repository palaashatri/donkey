// requested: get_frame_retsize
// resolved: get_frame_retsize @ 100256cb0


int get_frame_retsize(undefined8 param_1)

{
  char cVar1;
  int iVar2;
  longlong lVar3;
  int aiStackX_10 [6];
  
                    /* 0x256cb0  628  get_frame_retsize */
  lVar3 = FUN_10004bce0(0x3c,aiStackX_10,param_1);
  if (lVar3 < 1) {
    cVar1 = get_func_bitness(param_1);
    iVar2 = 1 << (cVar1 + 4U & 0x1f);
    return (int)(iVar2 + (iVar2 >> 0x1f & 7U)) >> 3;
  }
  return aiStackX_10[0];
}

