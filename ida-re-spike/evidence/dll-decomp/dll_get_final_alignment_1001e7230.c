// requested: get_final_alignment
// resolved: get_final_alignment @ 1001e7230


longlong get_final_alignment(undefined8 param_1,undefined8 param_2)

{
  uint uVar1;
  undefined8 uVar2;
  longlong lVar3;
  int aiStackX_18 [4];
  
                    /* 0x1e7230  607  get_final_alignment */
  uVar2 = ea2node();
  lVar3 = netnode_supval(uVar2,0x11,aiStackX_18,4,0x41);
  if ((lVar3 < 1) || (uVar1 = aiStackX_18[0] - 1, 0x1f < uVar1)) {
    uVar1 = calc_min_align(param_2);
  }
  lVar3 = (longlong)(int)uVar1;
  if ((*(uint *)(lRam0000000101fddb40 + 0x410) >> 0x1d & 1) == 0) {
    lVar3 = 1L << ((byte)uVar1 & 0x3f);
  }
  return lVar3;
}

