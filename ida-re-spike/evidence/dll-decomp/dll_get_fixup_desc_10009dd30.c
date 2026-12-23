// requested: get_fixup_desc
// resolved: get_fixup_desc @ 10009dd30


undefined * get_fixup_desc(undefined8 *param_1,undefined8 param_2,ushort *param_3)

{
  ushort uVar1;
  ulonglong uVar2;
  longlong lVar3;
  longlong lVar4;
  longlong lVar5;
  undefined *puVar6;
  undefined *puVar7;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  undefined *puStack_30;
  longlong lStack_28;
  undefined8 uStack_20;
  
                    /* 0x9dd30  619  get_fixup_desc */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar1 = *param_3;
  lVar5 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620);
  if ((short)uVar1 < 0) {
    if (((uVar1 & 0x7fff) == 0) || (*(ulonglong *)(lVar5 + 0x18) <= (ulonglong)(uVar1 & 0xffff7fff))
       ) goto code_r0x00010009b920;
    lVar5 = *(longlong *)(*(longlong *)(lVar5 + 0x10) + (ulonglong)(uVar1 & 0xffff7fff) * 0x10);
  }
  else {
    if (0xf < (ushort)(uVar1 - 1)) goto code_r0x00010009b920;
    lVar5 = *(longlong *)(&UNK_1019945e0 + (ulonglong)uVar1 * 8);
  }
  if (lVar5 != 0) {
    lVar5 = *(longlong *)(lVar5 + 8);
    if (lVar5 == 0) {
      FUN_10002cc20(param_1,&UNK_1019949c0);
    }
    else {
      lVar4 = func_0x0001015f0e20(lVar5);
      if (lVar4 == 0) {
        param_1[1] = 0;
      }
      else {
        FUN_10002b4d0(param_1,lVar5,lVar4);
      }
    }
    puStack_48 = (undefined *)0x0;
    lStack_40 = 0;
    uStack_38 = 0;
    FUN_1000e3a70(lVar3,&puStack_48,param_2,*(undefined8 *)(param_3 + 8));
    if ((*(uint *)(param_3 + 2) & 2) == 0) {
      puVar6 = &UNK_10198c24b;
      if (lStack_40 != 0) {
        puVar6 = puStack_48;
      }
      FUN_10002b590(param_1,&UNK_1019949e0,puVar6,
                    *(ulonglong *)(*(longlong *)(lVar3 + 0x18) + 0x10) &
                    *(ulonglong *)(param_3 + 0xc));
    }
    else {
      if ((*(uint *)(param_3 + 2) & 1) == 0) {
        if (*(longlong *)(param_3 + 8) == -1) {
          lVar5 = 0;
        }
        else {
          lVar5 = sel2para();
          lVar5 = lVar5 << 4;
        }
      }
      else {
        lVar5 = *(longlong *)(param_3 + 4);
      }
      lVar4 = *(longlong *)(param_3 + 0xc);
      puStack_30 = (undefined *)0x0;
      lStack_28 = 0;
      uStack_20 = 0;
      get_ea_name(&puStack_30,lVar4 + lVar5,0x15,0);
      puVar6 = &UNK_10198c24b;
      if (lStack_28 != 0) {
        puVar6 = puStack_30;
      }
      uVar2 = *(ulonglong *)(*(longlong *)(lVar3 + 0x18) + 0x10);
      puVar7 = &UNK_10198c24b;
      if (lStack_40 != 0) {
        puVar7 = puStack_48;
      }
      FUN_10002b590(param_1,&UNK_1019949c8,puVar7,uVar2 & *(ulonglong *)(param_3 + 0xc),
                    uVar2 & lVar4 + lVar5,puVar6);
      if (puStack_30 != (undefined *)0x0) {
        lStack_28 = 0;
        func_0x0001003afc60();
      }
    }
    puVar6 = &UNK_10198c24b;
    if ((param_3[2] & 1) != 0) {
      FUN_10002b590(param_1,&UNK_1019949f0,
                    *(ulonglong *)(*(longlong *)(lVar3 + 0x18) + 0x10) & *(ulonglong *)(param_3 + 4)
                   );
    }
    if ((param_3[2] & 4) != 0) {
      FUN_10002b430(param_1,&UNK_101994a00,7);
    }
    if ((param_3[2] & 8) != 0) {
      FUN_10002b430(param_1,&UNK_101994a08,0xb);
    }
    if (*(ulonglong *)(param_3 + 0x10) != 0) {
      FUN_10002b590(param_1,&UNK_101994a18,
                    *(ulonglong *)(*(longlong *)(lVar3 + 0x18) + 0x10) &
                    *(ulonglong *)(param_3 + 0x10));
    }
    if (param_1[1] != 0) {
      puVar6 = (undefined *)*param_1;
    }
    if (puStack_48 == (undefined *)0x0) {
      return puVar6;
    }
    lStack_40 = 0;
    func_0x0001003afc60();
    return puVar6;
  }
code_r0x00010009b920:
  FUN_10002b4d0(param_1,&UNK_1019949b0,0xd);
  puVar6 = &UNK_10198c24b;
  if (param_1[1] != 0) {
    puVar6 = (undefined *)*param_1;
  }
  return puVar6;
}

