// requested: find_defjump_from_table
// resolved: find_defjump_from_table @ 1001483a0


longlong find_defjump_from_table(undefined8 param_1,uint *param_2)

{
  int iVar1;
  uint uVar2;
  longlong lVar3;
  undefined8 uVar4;
  longlong lVar5;
  
                    /* 0x1483a0  444  find_defjump_from_table */
  lVar5 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lVar3 = *(longlong *)(param_2 + 6);
  if (lVar3 == -1) {
    if ((((*param_2 & 1) == 0) || ((*param_2 & 0x20) == 0)) || (*(longlong *)(param_2 + 2) == -1)) {
      return -1;
    }
    lVar3 = FUN_10013ab00(lVar5 + 0x538,param_1);
    if (lVar3 != 0) {
      uVar2 = *param_2;
      if ((uVar2 >> 9 & 1) == 0) {
        uVar4 = get_segm_base(lVar3);
        uVar2 = *param_2;
      }
      else {
        uVar4 = *(undefined8 *)(param_2 + 0xe);
      }
      iVar1 = func_0x0001001457c0(param_2);
      if ((uVar2 >> 0x16 & 1) == 0) {
        if ((uVar2 & 0x40) == 0) {
          uVar2 = (uint)(ushort)param_2[1];
        }
        else {
          uVar2 = 0;
        }
      }
      else {
        uVar2 = 0xffffffff;
      }
      lVar5 = FUN_100141880(lVar5,param_2,
                            (longlong)(int)(uVar2 * iVar1) + *(longlong *)(param_2 + 2),uVar4,lVar3)
      ;
      return lVar5;
    }
    lVar3 = -1;
  }
  return lVar3;
}

