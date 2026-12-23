// requested: get_node_info
// resolved: get_node_info @ 10024bb10


undefined8 get_node_info(longlong param_1,longlong param_2,uint param_3)

{
  char cVar1;
  int iVar2;
  undefined4 uVar3;
  undefined8 uVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong lStack_48;
  longlong lStack_40;
  longlong lStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  
                    /* 0x24bb10  721  get_node_info */
  lVar6 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lStack_38 = 0;
  lStack_30 = 0;
  uStack_28 = 0;
  uVar4 = FUN_10006ac40();
  if ((param_3 == 0) || (0xffff < (uint)(0xffffffff / (ulonglong)param_3))) {
    uVar7 = (ulonglong)(param_3 << 0x10);
  }
  else {
    uVar7 = 0xffffffffffffffff;
  }
  lVar5 = netnode_qgetblob(uVar4,&lStack_38,1,uVar7,0x67);
  if (lVar5 < 1) {
    uVar4 = 0;
  }
  else {
    lStack_48 = lStack_38;
    lStack_40 = lStack_30 + lStack_38;
    iVar2 = unpack_dd(&lStack_48);
    *(int *)(param_1 + 8) = iVar2 + -1;
    cVar1 = func_0x0001003b6bc0();
    if (cVar1 == '\0') {
      lVar5 = unpack_dq(&lStack_48,lStack_40);
      uVar7 = lVar5 - 1;
    }
    else {
      iVar2 = unpack_dd();
      uVar7 = (ulonglong)(iVar2 - 1);
      if (uVar7 == 0xffffffff) {
        uVar7 = 0xffffffffffffffff;
      }
    }
    *(ulonglong *)(param_1 + 0x18) = uVar7;
    if (uVar7 != 0xffffffffffffffff) {
      *(ulonglong *)(param_1 + 0x18) =
           uVar7 + param_2 & *(ulonglong *)(*(longlong *)(lVar6 + 0x18) + 0x10);
    }
    lVar6 = unpack_ds(&lStack_48,lStack_40,0);
    if ((lVar6 == 0) || (lVar5 = func_0x0001015f0e20(lVar6), lVar5 == 0)) {
      *(undefined8 *)(param_1 + 0x28) = 0;
    }
    else {
      FUN_10002b4d0(param_1 + 0x20,lVar6,lVar5);
    }
    iVar2 = unpack_dd(&lStack_48,lStack_40);
    *(int *)(param_1 + 0xc) = iVar2 + -1;
    uVar3 = unpack_dd(&lStack_48,lStack_40);
    *(undefined4 *)(param_1 + 0x10) = uVar3;
    uVar4 = 1;
  }
  if (lStack_38 != 0) {
    lStack_30 = 0;
    func_0x0001003afc60();
  }
  return uVar4;
}

