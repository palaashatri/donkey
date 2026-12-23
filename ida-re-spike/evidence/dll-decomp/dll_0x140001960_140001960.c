// requested: 0x140001960
// resolved: FUN_140001960 @ 140001960


undefined8 FUN_140001960(longlong param_1,ulonglong param_2,longlong param_3)

{
  char cVar1;
  byte bVar2;
  ushort uVar3;
  uint uVar4;
  longlong lVar5;
  longlong lVar6;
  undefined8 uVar7;
  undefined8 uVar8;
  ulonglong uVar9;
  undefined *puVar10;
  ulonglong uVar11;
  ulonglong uVar12;
  ulonglong uVar13;
  ulonglong uStackX_8;
  ulonglong uStack_58;
  undefined *puStack_50;
  longlong lStack_48;
  undefined8 uStack_40;
  ulonglong uStack_38;
  longlong lStack_30;
  
  func_0x0001400373aa(&uStackX_8,&UNK_14003ebb8,0,0);
  lVar5 = func_0x000140037536();
  uVar9 = uStackX_8;
  if ((param_1 == -1) && (param_3 == 0)) {
    uStack_58 = 0;
    param_1 = func_0x00014003736e(0x13);
    uVar13 = *(ulonglong *)(lVar5 + 0x10);
    param_3 = func_0x00014003736e(0x14);
    uVar9 = uStackX_8;
    param_3 = param_3 - param_1;
    lVar6 = func_0x0001400373b6(uStackX_8,0xffffffffffffffff,0x41);
    uStackX_8 = lVar6 + param_2;
    func_0x0001400373ce(uVar9,0xffffffffffffffff,&uStackX_8,8,0x41);
    puStack_50 = (undefined *)0x0;
    lStack_48 = 0;
    uStack_40 = 0;
    lVar6 = func_0x0001400373ec(uVar9,&puStack_50,0x73);
    while (-1 < lVar6) {
      uStackX_8 = 0;
      puVar10 = &UNK_140043491;
      if (lStack_48 != 0) {
        puVar10 = puStack_50;
      }
      lVar6 = func_0x0001400373e0(uVar9,puVar10,&uStackX_8,8,0x73);
      if (lVar6 != -1) {
        uStackX_8 = uStackX_8 + param_2 & *(ulonglong *)(lVar5 + 0x10);
        puVar10 = &UNK_140043491;
        if (lStack_48 != 0) {
          puVar10 = puStack_50;
        }
        func_0x0001400373e6(uVar9,puVar10,&uStackX_8,8,0x73);
      }
      puVar10 = &UNK_140043491;
      if (lStack_48 != 0) {
        puVar10 = puStack_50;
      }
      lVar6 = func_0x0001400373f2(uVar9,&puStack_50,puVar10,0x73);
    }
    if (puStack_50 != (undefined *)0x0) {
      lStack_48 = 0;
      func_0x0001400372ea();
    }
    uVar12 = 0xffffffffffffffff;
    uVar11 = param_2 + param_1 & uVar13;
    uVar13 = param_2;
  }
  else {
    uVar13 = param_2 - param_1;
    if (*(int *)(lVar5 + 0x18) != 8) {
      uVar13 = (ulonglong)(int)uVar13;
    }
    uVar12 = param_2 + param_3 & *(ulonglong *)(lVar5 + 0x10);
    func_0x0001400373f8(uStackX_8,param_1,param_2,param_3,0x41);
    uVar11 = param_2;
    uStack_58 = param_2;
  }
  uVar7 = func_0x00014003740a(param_1);
  uVar8 = func_0x00014003740a(uVar11);
  func_0x0001400373fe(uVar9,uVar7,uVar8,param_3,0x43);
  func_0x0001400373fe(uVar9,uVar7,uVar8,param_3,0x44);
  if (uStack_58 == 0) {
    uVar9 = func_0x0001400375ae();
  }
  else {
    uVar9 = func_0x0001400375b4(uStack_58 - 1);
  }
  for (; uVar9 < uVar12; uVar9 = func_0x0001400375b4(uVar9)) {
    puStack_50 = (undefined *)(((ulonglong)puStack_50 >> 0x10 & 0xffff) << 0x10);
    lStack_48 = 0;
    uStack_40 = 0xffffffffffffffff;
    uStack_38 = 0;
    lStack_30 = 0;
    cVar1 = func_0x0001400375a2(&puStack_50,uVar9);
    if (cVar1 != '\0') {
      uStack_38 = uStack_38 + uVar13 & *(ulonglong *)(lVar5 + 0x10);
      if ((short)puStack_50 == 1) {
        uVar3 = func_0x00014003748e(uVar9);
        if ((ulonglong)uVar3 + 2 + uVar9 != uStack_38 + lStack_30) {
          func_0x0001400374b2(uVar9,(uint)uVar3 + (int)uVar13 & 0xffff);
        }
      }
      else if ((short)puStack_50 == 4) {
        uVar4 = func_0x000140037494(uVar9);
        if ((ulonglong)uVar4 + 4 + uVar9 != uStack_38 + lStack_30) {
          func_0x0001400374b8(uVar9,uVar4 + (int)uVar13);
        }
      }
      else if ((short)puStack_50 == 0xc) {
        lVar6 = func_0x00014003749a(uVar9);
        if (lVar6 + 8 + uVar9 != lStack_30 + uStack_38) {
          func_0x0001400374be(uVar9,lVar6 + uVar13);
        }
      }
      else if ((short)puStack_50 == 0xd) {
        bVar2 = func_0x000140037488(uVar9);
        if ((ulonglong)bVar2 + 1 + uVar9 != uStack_38 + lStack_30) {
          func_0x0001400374ac(uVar9,bVar2 + uVar13);
        }
      }
      if (((ulonglong)puStack_50 & 0x100000000) != 0) {
        puStack_50 = (undefined *)((ulonglong)puStack_50 | 0x100000000);
        lStack_48 = lStack_48 + uVar13;
        uStack_38 = uStack_38 - uVar13;
      }
      func_0x0001400375a8(uVar9,&puStack_50);
    }
  }
  return 1;
}

