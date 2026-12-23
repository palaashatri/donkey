// requested: get_jtable_target
// resolved: get_jtable_target @ 1001484d0


undefined8 get_jtable_target(undefined8 param_1,uint *param_2,int param_3)

{
  longlong lVar1;
  uint uVar2;
  longlong lVar3;
  undefined8 uVar4;
  int iVar5;
  
                    /* 0x1484d0  672  get_jtable_target */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (*(longlong *)(param_2 + 2) != -1) {
    if ((*param_2 & 0x10000) == 0) {
      uVar2 = (uint)(ushort)param_2[1];
    }
    else {
      uVar2 = param_2[10];
    }
    if (param_3 < (int)uVar2) {
      lVar3 = FUN_10013ab00(lVar1 + 0x538,param_1);
      if (lVar3 == 0) {
        uVar4 = 0xffffffffffffffff;
      }
      else {
        uVar2 = *param_2;
        if ((uVar2 >> 9 & 1) == 0) {
          uVar4 = get_segm_base(lVar3);
          uVar2 = *param_2;
        }
        else {
          uVar4 = *(undefined8 *)(param_2 + 0xe);
        }
        uVar2 = uVar2 & 0x404;
        if (uVar2 == 0) {
          iVar5 = 2;
        }
        else if (uVar2 == 4) {
          iVar5 = 4;
        }
        else {
          iVar5 = 8;
          if (uVar2 == 0x400) {
            iVar5 = 1;
          }
        }
        uVar4 = FUN_100141880(lVar1,param_2,(longlong)(iVar5 * param_3) + *(longlong *)(param_2 + 2)
                              ,uVar4,lVar3);
      }
      return uVar4;
    }
  }
  return 0xffffffffffffffff;
}

