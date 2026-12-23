// requested: rename_encoding
// resolved: rename_encoding @ 1001d5940


undefined8 rename_encoding(int param_1,char *param_2)

{
  longlong lVar1;
  char cVar2;
  int iVar3;
  int iVar4;
  longlong lVar5;
  longlong lVar6;
  undefined8 uVar7;
  longlong lVar8;
  longlong *plVar9;
  undefined *puVar10;
  ulonglong uVar11;
  longlong lVar12;
  longlong lStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  longlong lStack_40;
  longlong lStack_38;
  undefined8 uStack_30;
  
                    /* 0x1d5940  1564  rename_encoding */
  lVar12 = *(longlong *)(lRam0000000101fddb40 + 0x618);
  uVar11 = (ulonglong)param_1;
  if ((param_2 == (char *)0x0) || (*param_2 == '\0')) {
    uVar7 = FUN_1001d1db0(lVar12,param_1);
    return uVar7;
  }
  if ((0 < param_1) && (uVar11 < *(ulonglong *)(lVar12 + 0x10))) {
    lVar1 = uVar11 * 0x18;
    puVar10 = &UNK_10198c24b;
    if (*(longlong *)(lVar1 + 8 + *(longlong *)(lVar12 + 8)) != 0) {
      puVar10 = *(undefined **)(lVar1 + *(longlong *)(lVar12 + 8));
    }
    iVar3 = func_0x0001015f0e32(puVar10,param_2);
    if (iVar3 != 0) {
      lStack_40 = 0;
      lStack_38 = 0;
      uStack_30 = 0;
      lVar5 = func_0x0001015f0e20(param_2);
      lVar8 = lVar5 + 1;
      lVar6 = 0;
      if (lVar8 != 0) {
        lVar6 = qvector_reserve(&lStack_40,0,lVar8,1);
        lStack_40 = lVar6;
      }
      lStack_38 = lVar8;
      func_0x0001015f0dc6(lVar6,param_2,lVar5);
      *(undefined1 *)(lStack_40 + lVar5) = 0;
      cVar2 = FUN_1000d3680(lVar12 + 8,&lStack_40);
      if (lStack_40 != 0) {
        lStack_38 = 0;
        qfree();
      }
      if (cVar2 == '\0') {
        iVar3 = get_encoding_bpu_by_name(puVar10);
        if (iVar3 == 1) {
          lVar8 = 0x20;
        }
        else if (iVar3 == 2) {
          lVar8 = 0x24;
        }
        else if (iVar3 == 4) {
          lVar8 = 0x28;
        }
        else {
          lVar8 = 0x40000001c;
        }
        if ((param_1 != *(int *)(lVar8 + lVar12)) ||
           (iVar4 = get_encoding_bpu_by_name(param_2), iVar4 == iVar3)) {
          lStack_58 = 0;
          lStack_50 = 0;
          uStack_48 = 0;
          lVar5 = func_0x0001015f0e20(param_2);
          lVar8 = lVar5 + 1;
          lVar6 = 0;
          if (lVar8 != 0) {
            lVar6 = qvector_reserve(&lStack_58,0,lVar8,1);
            lStack_58 = lVar6;
          }
          lStack_50 = lVar8;
          func_0x0001015f0dc6(lVar6,param_2,lVar5);
          *(undefined1 *)(lStack_58 + lVar5) = 0;
          FUN_1001d00d0(lVar12 + 8,uVar11,*(longlong *)(lVar12 + 8) + lVar1,&lStack_58,0xb2);
          plVar9 = (longlong *)(*(longlong *)(lVar12 + 8) + lVar1);
          if (plVar9 != &lStack_58) {
            lVar12 = lStack_50 + -1;
            if (lStack_50 == 0) {
              lVar12 = 0;
            }
            if (lVar12 == 0) {
              plVar9[1] = 0;
            }
            else {
              FUN_10002b4d0(plVar9,lStack_58);
            }
          }
          if (lStack_58 != 0) {
            lStack_50 = 0;
            qfree();
          }
          return 1;
        }
      }
    }
  }
  return 0;
}

