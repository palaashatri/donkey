// requested: add_encoding
// resolved: add_encoding @ 1001d51a0


ulonglong add_encoding(char *param_1)

{
  longlong lVar1;
  undefined8 *puVar2;
  longlong lVar3;
  int iVar4;
  longlong lVar5;
  undefined *puVar6;
  undefined *puVar7;
  undefined *puVar8;
  undefined8 *puVar9;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0x1d51a0  11  add_encoding */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x618);
  if ((param_1 != (char *)0x0) && (*param_1 != '\0')) {
    puStack_48 = (undefined *)0x0;
    lStack_40 = 0;
    uStack_38 = 0;
    lVar5 = func_0x0001015f0e20(param_1);
    lVar1 = lVar5 + 1;
    puVar6 = (undefined *)0x0;
    if (lVar1 != 0) {
      puVar6 = (undefined *)qvector_reserve(&puStack_48,0,lVar1,1);
      puStack_48 = puVar6;
    }
    lStack_40 = lVar1;
    func_0x0001015f0dc6(puVar6,param_1,lVar5);
    lVar1 = lStack_40;
    puVar6 = puStack_48;
    puStack_48[lVar5] = 0;
    puVar9 = *(undefined8 **)(lVar3 + 8);
    puVar2 = puVar9 + *(longlong *)(lVar3 + 0x10) * 3;
    if (puVar9 != puVar2) {
      do {
        puVar8 = &UNK_10198c24b;
        if (puVar9[1] != 0) {
          puVar8 = (undefined *)*puVar9;
        }
        puVar7 = &UNK_10198c24b;
        if (lVar1 != 0) {
          puVar7 = puVar6;
        }
        iVar4 = func_0x0001015f0e32(puVar7,puVar8);
      } while ((iVar4 != 0) && (puVar9 = puVar9 + 3, puVar9 != puVar2));
    }
    if (puVar6 != (undefined *)0x0) {
      lStack_40 = 0;
      func_0x0001003afc60(puVar6);
    }
    if (puVar9 != (undefined8 *)(*(longlong *)(lVar3 + 8) + *(ulonglong *)(lVar3 + 0x10) * 0x18)) {
      return ((longlong)puVar9 - *(longlong *)(lVar3 + 8)) / 0x18;
    }
    if (*(ulonglong *)(lVar3 + 0x10) < 0xff) {
      puStack_48 = (undefined *)0x0;
      lStack_40 = 0;
      uStack_38 = 0;
      lVar5 = func_0x0001015f0e20(param_1);
      lVar1 = lVar5 + 1;
      puVar6 = (undefined *)0x0;
      if (lVar1 != 0) {
        puVar6 = (undefined *)qvector_reserve(&puStack_48,0,lVar1,1);
        puStack_48 = puVar6;
      }
      lStack_40 = lVar1;
      func_0x0001015f0dc6(puVar6,param_1,lVar5);
      puStack_48[lVar5] = 0;
      lVar5 = *(longlong *)(lVar3 + 8);
      lVar1 = *(longlong *)(lVar3 + 0x10) * 0x18;
      FUN_1001d00d0(lVar3 + 8,lVar1 / 0x18,&puStack_48,0,0xb0);
      FUN_100090bb0(lVar3 + 8,lVar1 + lVar5,&puStack_48);
      if (puStack_48 != (undefined *)0x0) {
        lStack_40 = 0;
        func_0x0001003afc60();
      }
      return (ulonglong)(*(int *)(lVar3 + 0x10) - 1);
    }
  }
  return 0xffffffff;
}

