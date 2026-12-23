// requested: indexer_match_all
// resolved: indexer_match_all @ 100150990


void indexer_match_all(longlong *param_1,undefined8 *param_2,longlong param_3)

{
  undefined8 *puVar1;
  longlong lVar2;
  undefined8 *puVar3;
  longlong *plVar4;
  longlong *plVar5;
  longlong lVar6;
  longlong lVar7;
  ulonglong uVar8;
  longlong lVar9;
  undefined *puStack_78;
  longlong lStack_70;
  longlong lStack_68;
  longlong lStack_60;
  ulonglong uStack_58;
  longlong *plStack_50;
  longlong lStack_48;
  ulonglong uStack_40;
  
                    /* 0x150990  943  indexer_match_all */
  plVar5 = *(longlong **)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x738);
  if (*(char *)(*(longlong *)(*plVar5 + 0x668) + 0x201) != '\0') {
    plStack_50 = (longlong *)0x0;
    lStack_48 = 0;
    uStack_40 = 0;
    if (plVar5[7] != 0) {
      plStack_50 = (longlong *)qvector_reserve(&plStack_50,0,plVar5[7],0x18);
    }
    puVar1 = (undefined8 *)plVar5[6];
    for (puVar3 = (undefined8 *)*puVar1; puVar3 != puVar1; puVar3 = (undefined8 *)*puVar3) {
      if (uStack_40 < lStack_48 + 1U) {
        plStack_50 = (longlong *)qvector_reserve(&plStack_50,plStack_50,lStack_48 + 1U,0x18);
      }
      plVar5 = plStack_50 + lStack_48 * 3;
      if (plVar5 != (longlong *)0x0) {
        *plVar5 = 0;
        plVar5[1] = 0;
        plVar5[2] = 0;
      }
      lStack_48 = lStack_48 + 1;
      FUN_10015c7e0(puVar3[3],plVar5,param_2,param_3);
    }
    lVar2 = 0;
    lStack_68 = 0;
    lVar6 = 0;
    lStack_60 = 0;
    uVar8 = 0;
    uStack_58 = 0;
    plVar5 = plStack_50 + lStack_48 * 3;
    for (plVar4 = plStack_50; plVar4 != plVar5; plVar4 = plVar4 + 3) {
      puVar3 = (undefined8 *)*plVar4;
      puVar1 = puVar3 + plVar4[1];
      lVar9 = plVar4[1] * 8 >> 3;
      if (lVar9 != 0) {
        lVar7 = lVar6;
        if (uVar8 < (ulonglong)(lVar6 + lVar9)) {
          lVar2 = qvector_reserve(&lStack_68,lVar2,lVar6 + lVar9,8);
          lVar7 = lStack_60;
          lStack_68 = lVar2;
        }
        lVar6 = lVar2 + (lVar6 * 8 >> 3) * 8;
        func_0x0001015f0dc6(lVar6 + lVar9 * 8,lVar6,(lVar7 * 8 - lVar6) + lVar2 & 0xfffffffffffffff8
                           );
        if (puVar3 != puVar1) {
          lVar6 = lVar6 - (longlong)puVar3;
          do {
            *(undefined8 *)(lVar6 + (longlong)puVar3) = *puVar3;
            puVar3 = puVar3 + 1;
          } while (puVar3 != puVar1);
        }
        lVar6 = lStack_60 + lVar9;
        lVar2 = lStack_68;
        uVar8 = uStack_58;
        lStack_60 = lVar6;
      }
    }
    lVar2 = param_2[1];
    lStack_70 = lVar2 + -1;
    if (lVar2 == 0) {
      lStack_70 = 0;
    }
    puStack_78 = &UNK_10198c24b;
    if (lVar2 != 0) {
      puStack_78 = (undefined *)*param_2;
    }
    FUN_10015ef60(&lStack_68,&puStack_78,(longlong)*(int *)(param_3 + 8));
    uVar8 = uStack_58;
    lVar6 = lStack_60;
    lVar2 = lStack_68;
    lStack_68 = 0;
    lStack_60 = 0;
    uStack_58 = 0;
    if (*param_1 != 0) {
      param_1[1] = 0;
      func_0x0001003afc60(*param_1);
      param_1[2] = 0;
    }
    *param_1 = lVar2;
    param_1[1] = lVar6;
    param_1[2] = uVar8;
    if (lStack_68 != 0) {
      lStack_60 = 0;
      func_0x0001003afc60();
      lStack_68 = 0;
      uStack_58 = 0;
    }
    if (plStack_50 != (longlong *)0x0) {
      plVar5 = plStack_50;
      if (lStack_48 != 0) {
        lVar6 = 0;
        lVar2 = lStack_48;
        do {
          if (*(longlong *)(lVar6 + (longlong)plVar5) != 0) {
            *(undefined8 *)(lVar6 + 8 + (longlong)plVar5) = 0;
            func_0x0001003afc60();
            *(undefined8 *)(lVar6 + (longlong)plVar5) = 0;
            *(undefined8 *)(lVar6 + 0x10 + (longlong)plVar5) = 0;
            plVar5 = plStack_50;
          }
          lVar6 = lVar6 + 0x18;
          lVar2 = lVar2 + -1;
        } while (lVar2 != 0);
      }
      lStack_48 = 0;
      func_0x0001003afc60(plVar5);
    }
  }
  return;
}

