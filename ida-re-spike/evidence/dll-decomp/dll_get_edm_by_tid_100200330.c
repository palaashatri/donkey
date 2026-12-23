// requested: get_edm_by_tid
// resolved: get_edm_by_tid @ 100200330


longlong get_edm_by_tid(undefined8 *param_1,undefined8 *param_2,undefined8 param_3)

{
  undefined8 uVar1;
  byte bVar2;
  char cVar3;
  int iVar4;
  longlong *plVar5;
  longlong lVar6;
  undefined *puVar7;
  undefined8 *puVar8;
  undefined8 *puVar9;
  longlong lVar10;
  longlong lVar11;
  undefined *puVar12;
  undefined8 uStackX_10;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0x200330  581  get_edm_by_tid */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  lVar10 = -1;
  uStackX_10 = 0;
  iVar4 = FUN_1001f8a40(uVar1,param_3,1,&uStackX_10);
  if ((iVar4 != 0) && (bVar2 = get_tinfo_property(uStackX_10,2), (bVar2 & 0x3f) == 0x2d)) {
    puStack_48 = (undefined *)0x0;
    lStack_40 = 0;
    uStack_38 = 0;
    cVar3 = FUN_1001ff690(uVar1,&puStack_48,param_3);
    if ((cVar3 != '\0') &&
       (plVar5 = (longlong *)get_tinfo_property(uStackX_10,0x136), plVar5 != (longlong *)0x0)) {
      puVar12 = &UNK_10198c24b;
      if (lStack_40 != 0) {
        puVar12 = puStack_48;
      }
      lVar11 = plVar5[1];
      if (lVar11 != 0) {
        lVar6 = -1;
        if (lVar11 != -1) {
          lVar6 = lVar11;
        }
        puVar8 = (undefined8 *)*plVar5;
        puVar9 = puVar8 + lVar6 * 7;
        for (; puVar8 != puVar9; puVar8 = puVar8 + 7) {
          puVar7 = &UNK_10198c24b;
          if (puVar8[1] != 0) {
            puVar7 = (undefined *)*puVar8;
          }
          iVar4 = func_0x0001015f0e32(puVar7,puVar12);
          if (iVar4 == 0) {
            lVar10 = ((longlong)puVar8 - *plVar5) / 0x38;
            if ((lVar10 != -1) && (param_2 != (undefined8 *)0x0)) {
              puVar8 = (undefined8 *)(lVar10 * 0x38 + *plVar5);
              if (param_2 != puVar8) {
                lVar11 = puVar8[1] + -1;
                if (puVar8[1] == 0) {
                  lVar11 = 0;
                }
                if (lVar11 == 0) {
                  param_2[1] = 0;
                }
                else {
                  FUN_10002b4d0(param_2,*puVar8);
                }
              }
              if (param_2 + 3 != puVar8 + 3) {
                lVar11 = puVar8[4] + -1;
                if (puVar8[4] == 0) {
                  lVar11 = 0;
                }
                if (lVar11 == 0) {
                  param_2[4] = 0;
                }
                else {
                  FUN_10002b4d0(param_2 + 3,puVar8[3]);
                }
              }
              param_2[6] = puVar8[6];
            }
            break;
          }
        }
      }
    }
    if (puStack_48 != (undefined *)0x0) {
      func_0x0001003afc60(puStack_48);
    }
  }
  if (param_1 != (undefined8 *)0x0) {
    uVar1 = *param_1;
    *param_1 = uStackX_10;
    uStackX_10 = uVar1;
  }
  clear_tinfo_t(&uStackX_10);
  return lVar10;
}

