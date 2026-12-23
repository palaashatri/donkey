// requested: 0x1003044c0
// resolved: FUN_1003044c0 @ 1003044c0


longlong FUN_1003044c0(longlong *param_1,uint *param_2,char param_3,longlong param_4)

{
  uint *puVar1;
  undefined8 uVar2;
  code *pcVar3;
  ulonglong uVar4;
  char cVar5;
  int iVar6;
  int iVar7;
  undefined8 *puVar8;
  longlong lVar9;
  uint *puVar10;
  ulonglong uVar11;
  longlong lVar12;
  undefined *puVar13;
  undefined8 uStack_68;
  undefined8 uStack_60;
  longlong *plStack_58;
  longlong lStack_50;
  ulonglong uStack_48;
  undefined8 uStack_40;
  undefined *puStack_38;
  char cStack_30;
  char cStack_2f;
  
  lStack_50 = 0;
  uStack_48 = 0;
  uStack_40 = 0;
  cStack_30 = '\0';
  if (((undefined8 *)*param_1)[1] == 0) {
    puStack_38 = &UNK_10198c24b;
  }
  else {
    puStack_38 = *(undefined **)*param_1;
  }
  puVar1 = param_2 + 0x24;
  *puVar1 = 0;
  puVar10 = param_2;
  plStack_58 = param_1;
  cStack_2f = param_3;
  if (param_2 != puVar1) {
    do {
      FUN_100036860(puVar10,0);
      puVar10 = puVar10 + 6;
    } while (puVar10 != puVar1);
  }
  iVar7 = 0;
  uStack_68 = FUN_1001d9660(*plStack_58);
  uStack_60 = FUN_1001d9600(*plStack_58);
  if (cStack_30 == '\0') {
    iVar6 = FUN_100368e70(*plStack_58,&lStack_50,&uStack_68,0);
    if (iVar6 != 0) {
      iVar7 = FUN_100302e50(&plStack_58,param_2,param_4,0);
    }
  }
  else {
    FUN_100368e70(*plStack_58,&lStack_50,&uStack_68,1);
  }
  cVar5 = FUN_100303650(&plStack_58);
  if (cVar5 == '\0') {
    iVar6 = FUN_100302e50(&plStack_58,param_2,param_4,2);
    iVar7 = iVar7 + iVar6;
  }
  cVar5 = FUN_100303d50(&plStack_58);
  if (cVar5 == '\0') {
    iVar6 = FUN_100302e50(&plStack_58,param_2,param_4,3);
    iVar7 = iVar7 + iVar6;
  }
  if (*(char *)((longlong)plStack_58 + 0x731) != '\0') {
    switch_dbctx((longlong)*(int *)(*plStack_58 + 0x58));
    uVar11 = uStack_48;
    FUN_100305d80(&plStack_58);
    FUN_100305d80(&plStack_58);
    uVar4 = uStack_48;
    if ((cStack_30 == '\0') && (iVar6 = (int)uStack_48, uVar11 != uStack_48)) {
      if ((cStack_2f == '\0') || (param_4 != 0)) {
        puVar8 = (undefined8 *)&UNK_1019bb9f0;
        while (*(int *)(puVar8 + 1) != 4) {
          puVar8 = puVar8 + 2;
          if (puVar8 == (undefined8 *)&UNK_1019bba40) {
            if (under_debugger == '\0') {
              interr(0xb11);
              pcVar3 = (code *)swi(3);
              lVar9 = (*pcVar3)();
              return lVar9;
            }
            pcVar3 = (code *)swi(3);
            lVar9 = (*pcVar3)();
            return lVar9;
          }
        }
        uVar2 = *puVar8;
        if ((cStack_2f == '\0') && (*puVar1 == 0)) {
          FUN_10004bc80(&UNK_1019bc038);
        }
        uVar11 = 0;
        if (uVar4 != 0) {
          do {
            puVar13 = &UNK_10198c24b;
            if (*(longlong *)(lStack_50 + 8 + uVar11 * 0x18) != 0) {
              puVar13 = *(undefined **)(lStack_50 + uVar11 * 0x18);
            }
            if (param_4 != 0) {
              if (uVar11 < 8) {
                FUN_10002b590(param_4,&UNK_1019986e8,uVar2,puVar13);
              }
              else if (uVar11 == 8) {
                FUN_10002b590(param_4,&UNK_1019bc058,uVar4 - 8);
              }
            }
            if (cStack_2f == '\0') {
              FUN_10004bc80(&UNK_1019bc070,uVar2,puVar13);
            }
            else if (uVar11 == 8) break;
            uVar11 = uVar11 + 1;
          } while (uVar11 < uVar4);
        }
      }
      *puVar1 = *puVar1 | 0x10;
      lVar9 = *(longlong *)(param_2 + 0x18);
      uVar11 = *(ulonglong *)(param_2 + 0x1a);
      uVar2 = *(undefined8 *)(param_2 + 0x1c);
      *(longlong *)(param_2 + 0x18) = lStack_50;
      *(ulonglong *)(param_2 + 0x1a) = uStack_48;
      *(undefined8 *)(param_2 + 0x1c) = uStack_40;
      lStack_50 = lVar9;
      uStack_48 = uVar11;
      uStack_40 = uVar2;
      if (lVar9 != 0) {
        if (uVar11 != 0) {
          lVar12 = 0;
          do {
            if (*(longlong *)(lVar12 + lVar9) != 0) {
              *(undefined8 *)(lVar12 + 8 + lVar9) = 0;
              func_0x0001003afc60();
              *(undefined8 *)(lVar12 + lVar9) = 0;
              *(undefined8 *)(lVar12 + 0x10 + lVar9) = 0;
              lVar9 = lStack_50;
            }
            lVar12 = lVar12 + 0x18;
            uVar11 = uVar11 - 1;
          } while (uVar11 != 0);
        }
        uStack_48 = 0;
        func_0x0001003afc60(lVar9);
        lStack_50 = 0;
        uStack_40 = 0;
      }
      iVar7 = iVar7 + iVar6;
    }
  }
  cVar5 = FUN_100304a10(&plStack_58);
  if (cVar5 == '\0') {
    iVar6 = FUN_100302e50(&plStack_58,param_2,param_4,5);
    iVar7 = iVar7 + iVar6;
  }
  if (lStack_50 != 0) {
    lVar9 = lStack_50;
    if (uStack_48 != 0) {
      lVar12 = 0;
      uVar11 = uStack_48;
      do {
        if (*(longlong *)(lVar12 + lVar9) != 0) {
          *(undefined8 *)(lVar12 + 8 + lVar9) = 0;
          func_0x0001003afc60();
          *(undefined8 *)(lVar12 + lVar9) = 0;
          *(undefined8 *)(lVar12 + 0x10 + lVar9) = 0;
          lVar9 = lStack_50;
        }
        lVar12 = lVar12 + 0x18;
        uVar11 = uVar11 - 1;
      } while (uVar11 != 0);
    }
    uStack_48 = 0;
    func_0x0001003afc60(lVar9);
  }
  return (longlong)iVar7;
}

