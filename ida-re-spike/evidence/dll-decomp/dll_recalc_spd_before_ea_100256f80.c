// requested: recalc_spd_before_ea
// resolved: recalc_spd_before_ea @ 100256f80


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong recalc_spd_before_ea(longlong param_1,ulonglong param_2)

{
  char cVar1;
  longlong lVar2;
  int iVar3;
  ulonglong uVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong in_RAX;
  longlong lVar7;
  bool bVar8;
  undefined1 auStack_1f8 [32];
  char cStack_1d8;
  char acStack_1d7 [7];
  ulonglong uStack_1d0;
  longlong lStack_1c8;
  longlong lStack_1c0;
  ulonglong uStack_1b8;
  undefined1 uStack_1b0;
  undefined1 auStack_1a8 [368];
  ulonglong uStack_38;
  
                    /* 0x256f80  1508  recalc_spd_before_ea */
  if (param_1 == 0) {
    return in_RAX & 0xffffffffffffff00;
  }
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_1f8;
  uVar4 = func_0x00010006c820(lVar2,param_2);
  if ((uVar4 & 2) == 0) {
    iVar3 = find_sp_value(&lStack_1c0,param_2,0xffffffff);
    if (iVar3 == 1) {
      FUN_100255c70(lVar2,param_1,param_2,lStack_1c0);
    }
    else {
      uStack_1b8 = 0xffffffffffffffff;
      uStack_1b0 = 0;
      FUN_1000b2c10(lVar2,&uStack_1b8,param_2);
      uVar4 = uStack_1b8;
      while (uStack_1b8 = uVar4, uVar4 < param_2) {
        iVar3 = FUN_10021b630(lVar2,param_1,uVar4);
        if (-1 < iVar3) {
          lVar7 = 0;
          lStack_1c8 = 0;
          bVar8 = (*(uint *)(*(longlong *)(lVar2 + 0x10) + 8) & 0x800000) != 0;
          uStack_1d0 = uVar4;
          if ((*(uint *)(*(longlong *)(lVar2 + 0x10) + 8) & 0x800000) == 0) {
            cVar1 = cStack_1d8;
          }
          else {
            acStack_1d7[0] = '\x01';
            cStack_1d8 = '\x01';
            lVar5 = FUN_10004bce0(0x2d,&uStack_1d0,acStack_1d7,&cStack_1d8);
            bVar8 = lVar5 == 1;
            cVar1 = cStack_1d8;
            if (bVar8) {
              cVar1 = acStack_1d7[0];
            }
          }
          if (((bVar8) && (uStack_1d0 != 0xffffffffffffffff)) && (cVar1 != '\0')) {
            func_0x000100048a90(auStack_1a8);
            iVar3 = FUN_1000b5d00(lVar2,auStack_1a8,uStack_1d0,0);
            if ((iVar3 < 1) || (lVar5 = FUN_10004bce0(0x51,&lStack_1c8,auStack_1a8), lVar5 != 1)) {
              lStack_1c8 = 0;
            }
          }
          lVar5 = FUN_100253340(lVar2,param_1,uVar4);
          if (lVar5 == 0) {
            lVar5 = 0;
          }
          else {
            lVar5 = *(longlong *)(lVar5 + 8);
          }
          lVar5 = lStack_1c8 + lVar5;
          lStack_1c0 = lVar5;
          if ((param_1 != 0) && (uVar4 = get_aflags(param_2), (uVar4 & 2) == 0)) {
            lVar6 = FUN_100253340(lVar2,param_1,param_2);
            if (lVar6 != 0) {
              lVar7 = *(longlong *)(lVar6 + 8);
            }
            if (lVar7 != lVar5) {
              lVar6 = FUN_1002532d0(lVar2,param_1,param_2);
              FUN_10024f7e0(lVar2,param_1,param_2,(lVar5 - lVar7) + lVar6);
            }
          }
          break;
        }
        FUN_1000b2ef0(lVar2,&uStack_1b8,param_2);
        uVar4 = uStack_1b8;
      }
    }
  }
  uVar4 = FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_1f8);
  return uVar4;
}

