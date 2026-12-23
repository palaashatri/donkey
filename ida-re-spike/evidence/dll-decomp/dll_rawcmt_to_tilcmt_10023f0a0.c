// requested: rawcmt_to_tilcmt
// resolved: rawcmt_to_tilcmt @ 10023f0a0


void rawcmt_to_tilcmt(ulonglong *param_1)

{
  longlong *plVar1;
  ulonglong uVar2;
  int iVar3;
  ulonglong uVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  longlong lVar9;
  longlong lStack_58;
  longlong lStack_50;
  ulonglong uStack_48;
  
                    /* 0x23f0a0  1491  rawcmt_to_tilcmt */
  if (param_1 != (ulonglong *)0x0) {
    lStack_58 = 0;
    lStack_50 = 0;
    uStack_48 = 0;
    lVar6 = param_1[1] - 1;
    if (param_1[1] == 0) {
      lVar6 = 0;
    }
    uVar7 = lVar6 + *param_1;
    uVar2 = *param_1;
    while (uVar2 < uVar7) {
      uVar4 = func_0x0001015f0da8(uVar2,&UNK_101991958);
      uVar8 = uVar7;
      if (uVar4 != 0) {
        uVar8 = uVar4;
      }
      lVar6 = uVar8 - uVar2;
      if (uStack_48 < lStack_50 + 1U) {
        lStack_58 = qvector_reserve(&lStack_58,lStack_58,lStack_50 + 1U,0x18);
      }
      plVar1 = (longlong *)(lStack_58 + lStack_50 * 0x18);
      *plVar1 = 0;
      plVar1[1] = 0;
      plVar1[2] = 0;
      lStack_50 = lStack_50 + 1;
      lVar9 = plVar1[1] + -1;
      if (plVar1[1] == 0) {
        lVar9 = 0;
      }
      uVar8 = lVar9 + 1 + lVar6;
      if ((ulonglong)plVar1[2] < uVar8) {
        lVar5 = qvector_reserve(plVar1,*plVar1,uVar8,1);
        *plVar1 = lVar5;
      }
      plVar1[1] = uVar8;
      *(undefined1 *)(lVar9 + lVar6 + *plVar1) = 0;
      func_0x0001015f0dc6(*plVar1 + lVar9,uVar2,lVar6);
      uVar2 = uVar4 + 1;
      if (uVar4 == 0) {
        uVar2 = uVar7;
      }
    }
    lVar6 = param_1[1] - 1;
    if (param_1[1] == 0) {
      lVar6 = 0;
    }
    if ((lVar6 != 0) && (iVar3 = strncmp(lVar6 + (*param_1 - 1),&UNK_101991958,1), iVar3 == 0)) {
      if (uStack_48 < lStack_50 + 1U) {
        lStack_58 = qvector_reserve(&lStack_58,lStack_58,lStack_50 + 1U,0x18);
      }
      *(undefined8 *)(lStack_58 + lStack_50 * 0x18) = 0;
      *(undefined8 *)(lStack_58 + 8 + lStack_50 * 0x18) = 0;
      *(undefined8 *)(lStack_58 + 0x10 + lStack_50 * 0x18) = 0;
      lStack_50 = lStack_50 + 1;
    }
    FUN_10023b890(param_1,&lStack_58);
    if (lStack_58 != 0) {
      lVar6 = lStack_58;
      if (lStack_50 != 0) {
        lVar5 = 0;
        lVar9 = lStack_50;
        do {
          if (*(longlong *)(lVar5 + lVar6) != 0) {
            *(undefined8 *)(lVar5 + 8 + lVar6) = 0;
            qfree();
            *(undefined8 *)(lVar5 + lVar6) = 0;
            *(undefined8 *)(lVar5 + 0x10 + lVar6) = 0;
            lVar6 = lStack_58;
          }
          lVar5 = lVar5 + 0x18;
          lVar9 = lVar9 + -1;
        } while (lVar9 != 0);
      }
      lStack_50 = 0;
      qfree(lVar6);
    }
  }
  return;
}

