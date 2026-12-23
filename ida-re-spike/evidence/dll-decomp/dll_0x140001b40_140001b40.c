// requested: 0x140001b40
// resolved: FUN_140001b40 @ 140001b40


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001b40(longlong param_1)

{
  longlong lVar1;
  short sVar2;
  int iVar3;
  longlong lVar4;
  ulonglong uVar5;
  undefined8 uVar6;
  undefined8 uVar7;
  undefined1 auStack_68 [32];
  longlong lStack_48;
  ushort uStack_40;
  short sStack_3e;
  undefined1 auStack_38 [6];
  short sStack_32;
  ushort uStack_30;
  undefined2 uStack_20;
  ulonglong uStack_18;
  
  uStack_18 = _DAT_14000b040 ^ (ulonglong)auStack_68;
  func_0x000140005894(&lStack_48,&UNK_140007780,0,0);
  if (param_1 == 0) {
    if (lStack_48 != -1) {
      func_0x0001400058a6(lStack_48,0xffffffffffffffff,0x41);
    }
    goto DAT_140001d13;
  }
  if (lStack_48 == -1) {
    lVar4 = 0;
  }
  else {
    func_0x00014000589a(lStack_48,auStack_38,0x1c);
    lVar4 = func_0x000140005882(param_1,auStack_38,0x1c);
    if (lVar4 != 0x1c) goto DAT_140001d13;
    if (sStack_32 != 0) {
      iVar3 = FUN_140003310(param_1,uStack_20);
      if (iVar3 == 0) goto DAT_140001d13;
      for (uVar5 = func_0x0001400058b2(lStack_48,0x41); uVar5 != 0xffffffffffffffff;
          uVar5 = func_0x0001400058b8(lStack_48,uVar5,0x41)) {
        sStack_3e = func_0x000140005870(0xc);
        sStack_3e = (short)(uVar5 >> 4) - sStack_3e;
        uStack_40 = (ushort)uVar5 & 0xf;
        lVar4 = func_0x000140005882(param_1,&uStack_40,4);
        if (lVar4 != 4) goto DAT_140001d13;
      }
    }
    lVar4 = (ulonglong)uStack_30 << 4;
    iVar3 = FUN_140003310(param_1,lVar4);
    if (iVar3 == 0) goto DAT_140001d13;
  }
  lVar1 = lStack_48;
  sVar2 = func_0x000140005870(0xc);
  FUN_140003180(-sVar2,0,lVar1);
  uVar6 = func_0x000140005870(0x16);
  uVar7 = func_0x000140005870(0x15);
  func_0x000140005954(param_1,lVar4,uVar7,uVar6);
  uVar6 = func_0x000140005870(0xc);
  FUN_140003180(uVar6,0,lStack_48);
DAT_140001d13:
  FUN_140005b40(uStack_18 ^ (ulonglong)auStack_68);
  return;
}

