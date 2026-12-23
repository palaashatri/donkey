// requested: create_multirange_qflow_chart
// resolved: create_multirange_qflow_chart @ 10024b660


char create_multirange_qflow_chart(longlong param_1,longlong *param_2)

{
  char cVar1;
  longlong *plVar2;
  undefined8 uVar3;
  longlong *plVar4;
  int iVar5;
  longlong lVar6;
  ulonglong uVar7;
  char cVar8;
  bool bVar9;
  longlong lStack_58;
  undefined8 uStack_50;
  longlong lStack_48;
  undefined4 uStack_40;
  ulonglong uStack_38;
  ulonglong uStack_30;
  ulonglong uStack_28;
  
                    /* 0x24b660  230  create_multirange_qflow_chart */
  uVar3 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  *(undefined8 *)(param_1 + 0x38) = 0;
  *(undefined8 *)(param_1 + 0x28) = 0xffffffffffffffff;
  *(undefined8 *)(param_1 + 0x30) = 0xffffffffffffffff;
  *(uint *)(param_1 + 0x40) = *(uint *)(param_1 + 0x40) | 8;
  *(undefined4 *)(param_1 + 0x60) = 0;
  if (*(longlong *)(param_1 + 0x48) != 0) {
    FUN_100220110(param_1 + 0x48,0);
    func_0x0001003afc60(*(undefined8 *)(param_1 + 0x48));
    *(undefined8 *)(param_1 + 0x48) = 0;
    *(undefined8 *)(param_1 + 0x58) = 0;
  }
  lStack_58 = 0;
  uStack_50 = 0;
  lStack_58 = FUN_1015ef998(0x30);
  *(longlong *)lStack_58 = lStack_58;
  *(longlong *)(lStack_58 + 8) = lStack_58;
  *(longlong *)(lStack_58 + 0x10) = lStack_58;
  *(undefined2 *)(lStack_58 + 0x18) = 0x101;
  cVar8 = '\x01';
  iVar5 = 0;
  uVar7 = param_2[1];
  if (uVar7 != 0) {
    lVar6 = 0;
    do {
      bVar9 = cVar8 == '\0';
      cVar8 = '\0';
      if (bVar9) break;
      uStack_30 = *(ulonglong *)(lVar6 + 8 + *param_2);
      uStack_38 = *(ulonglong *)(lVar6 + *param_2);
      lStack_48 = 0;
      uStack_40 = 0xffffffff;
      cVar8 = uStack_38 < uStack_30;
      iVar5 = iVar5 + 1;
      uStack_28 = uStack_38;
      if (uStack_38 < uStack_30) {
        cVar8 = FUN_100246750(uVar3,param_1,&lStack_48,&lStack_58,(longlong)iVar5 == uVar7);
      }
      if (lStack_48 != 0) {
        func_0x0001002242a0(lStack_48,0);
      }
      lVar6 = lVar6 + 0x10;
      uVar7 = param_2[1];
    } while ((ulonglong)(longlong)iVar5 < uVar7);
  }
  cVar1 = *(char *)((longlong)*(longlong **)(lStack_58 + 8) + 0x19);
  plVar4 = *(longlong **)(lStack_58 + 8);
  while (cVar1 == '\0') {
    FUN_10002a4c0(&lStack_58,&lStack_58,plVar4[2]);
    plVar2 = (longlong *)*plVar4;
    func_0x0001015ef9d4(plVar4,0x30);
    plVar4 = plVar2;
    cVar1 = *(char *)((longlong)plVar2 + 0x19);
  }
  func_0x0001015ef9d4(lStack_58,0x30);
  return cVar8;
}

