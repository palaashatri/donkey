// requested: set_tinfo_attr
// resolved: set_tinfo_attr @ 1000e24a0


undefined8 set_tinfo_attr(ulonglong *param_1,undefined8 *param_2,char param_3)

{
  ulonglong uVar1;
  longlong *plVar2;
  int iVar3;
  undefined8 uVar4;
  longlong lVar5;
  ulonglong *puVar6;
  undefined8 *puVar7;
  longlong *plVar8;
  undefined *puVar9;
  undefined8 *puVar10;
  undefined *puVar11;
  longlong lVar12;
  longlong lVar13;
  longlong lStack_58;
  longlong lStack_50;
  longlong lStack_48;
  
                    /* 0xe24a0  1694  set_tinfo_attr */
  plVar8 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if ((ulonglong)param_2[1] < 2) {
code_r0x0001000dcc4d:
    uVar4 = 0;
  }
  else {
    uVar4 = *(undefined8 *)(*plVar8 + 0x700);
    uVar1 = *param_1;
    if (0xff < uVar1) {
      lVar5 = FUN_1000d2390(uVar4,uVar1);
      puVar6 = (ulonglong *)FUN_1000d2390(uVar4,uVar1);
      if (((*(byte *)((longlong)puVar6 + 0x44) & 0x70) == 0x70) && (0xff < *puVar6)) {
        FUN_1000d2390(uVar4);
      }
      if (((lVar5 != 0) && (plVar2 = *(longlong **)(lVar5 + 0x28), plVar2 != (longlong *)0x0)) &&
         ((*(longlong *)(lVar5 + 0x20) == 0 || ((*(byte *)(lVar5 + 0x44) & 0x70) == 0x70)))) {
        puVar10 = (undefined8 *)(plVar2[1] * 0x30 + *plVar2);
        puVar7 = (undefined8 *)FUN_1000c42e0(*plVar2,puVar10,param_2);
        if (puVar7 == puVar10) {
          FUN_1000d77e0(plVar2,param_2);
          return 1;
        }
        puVar11 = &UNK_10198c24b;
        puVar9 = &UNK_10198c24b;
        if (param_2[1] != 0) {
          puVar9 = (undefined *)*param_2;
        }
        if (puVar7[1] != 0) {
          puVar11 = (undefined *)*puVar7;
        }
        iVar3 = func_0x0001015f0e32(puVar11,puVar9);
        if (iVar3 != 0) {
          FUN_1000d3ef0(plVar2,puVar7,param_2);
          return 1;
        }
        if (param_3 != '\0') {
          FUN_1000c5960(puVar7 + 3,param_2 + 3);
          return 1;
        }
        goto code_r0x0001000dcc4d;
      }
    }
    lStack_58 = 0;
    lStack_50 = 0;
    lStack_48 = 0;
    FUN_1000d77e0(&lStack_58,param_2);
    lVar13 = lStack_50;
    lVar5 = lStack_58;
    if ((((char)*param_1 == '\0') || (lStack_50 == 0)) || (*(ulonglong *)(lStack_58 + 8) < 2)) {
code_r0x0001000dcee0:
      uVar4 = 0;
    }
    else {
      puVar10 = (undefined8 *)(lStack_50 * 0x30 + lStack_58);
      for (puVar7 = (undefined8 *)(lStack_58 + 0x30); puVar7 != puVar10; puVar7 = puVar7 + 6) {
        puVar9 = &UNK_10198c24b;
        if (puVar7[1] != 0) {
          puVar9 = (undefined *)*puVar7;
        }
        puVar11 = &UNK_10198c24b;
        if (puVar7[-5] != 0) {
          puVar11 = (undefined *)puVar7[-6];
        }
        iVar3 = func_0x0001015f0e32(puVar11,puVar9);
        if (-1 < iVar3) goto code_r0x0001000dcee0;
      }
      lVar5 = FUN_1000cd900(*plVar8,param_1,1);
      if (lStack_50 == 0) {
        plVar8 = *(longlong **)(lVar5 + 0x28);
        if (plVar8 != (longlong *)0x0) {
          if (*plVar8 != 0) {
            FUN_1000d95a0(plVar8,0);
            qfree(*plVar8);
            *plVar8 = 0;
            plVar8[2] = 0;
          }
          qfree(plVar8);
        }
        *(undefined8 *)(lVar5 + 0x28) = 0;
        uVar4 = 1;
        lVar5 = lStack_58;
        lVar13 = lStack_50;
      }
      else {
        plVar8 = *(longlong **)(lVar5 + 0x28);
        if (plVar8 == (longlong *)0x0) {
          plVar8 = (longlong *)qalloc_or_throw(0x18);
          if (plVar8 == (longlong *)0x0) {
            plVar8 = (longlong *)0x0;
          }
          else {
            *plVar8 = 0;
            plVar8[1] = 0;
            plVar8[2] = 0;
          }
          *(longlong **)(lVar5 + 0x28) = plVar8;
        }
        lVar5 = *plVar8;
        lVar13 = plVar8[1];
        lVar12 = plVar8[2];
        *plVar8 = lStack_58;
        plVar8[1] = lStack_50;
        plVar8[2] = lStack_48;
        uVar4 = 1;
        lStack_58 = lVar5;
        lStack_50 = lVar13;
        lStack_48 = lVar12;
      }
    }
    if (lVar5 != 0) {
      if (lVar13 != 0) {
        lVar12 = 0;
        do {
          plVar8 = (longlong *)(lVar12 + lVar5);
          if (plVar8[3] != 0) {
            plVar8[4] = 0;
            qfree();
            plVar8[3] = 0;
            plVar8[5] = 0;
            lVar5 = lStack_58;
          }
          if (*plVar8 != 0) {
            plVar8[1] = 0;
            qfree();
            *plVar8 = 0;
            plVar8[2] = 0;
            lVar5 = lStack_58;
          }
          lVar12 = lVar12 + 0x30;
          lVar13 = lVar13 + -1;
        } while (lVar13 != 0);
      }
      lStack_50 = 0;
      qfree(lVar5);
    }
  }
  return uVar4;
}

