// requested: rangeset_t_intersect
// resolved: rangeset_t_intersect @ 1003c4c90


char rangeset_t_intersect(longlong *param_1,longlong *param_2)

{
  longlong *plVar1;
  ulonglong uVar2;
  int iVar3;
  char cVar4;
  ulonglong *puVar5;
  ulonglong *puVar6;
  longlong lVar7;
  undefined4 *puVar8;
  longlong lVar9;
  int iVar10;
  longlong lVar11;
  longlong lVar12;
  int iVar13;
  char cStackX_8;
  ulonglong *puStackX_20;
  undefined8 uStack_b8;
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  longlong lStack_a0;
  longlong lStack_98;
  undefined8 uStack_90;
  int iStack_88;
  char cStack_84;
  ulonglong uStack_80;
  ulonglong uStack_78;
  ulonglong uStack_70;
  int iStack_68;
  char cStack_64;
  ulonglong *puStack_60;
  longlong lStack_58;
  ulonglong uStack_50;
  
                    /* 0x3c4c90  1480  rangeset_t_intersect */
  plVar1 = param_1 + 1;
  if (*plVar1 == 0) {
    return '\0';
  }
  iStack_88 = (int)param_1[4];
  if (param_2[1] == 0) {
    uStack_80 = 0;
    uStack_78 = 0;
    uStack_70 = 0;
    iStack_68 = iStack_88;
    if ((iStack_88 == -1) || (cVar4 = must_journal(), cVar4 == '\0')) {
      cStack_64 = '\0';
    }
    else {
      cStack_64 = '\x01';
    }
    FUN_1003c3f40(&uStack_80,*param_1,*plVar1 * 0x10 + *param_1);
    if (*param_1 != 0) {
      param_1[1] = 0;
      qfree();
      *param_1 = 0;
      param_1[2] = 0;
    }
    param_1[3] = 0;
    if ((cStack_64 != '\0') && (uStack_78 != 0)) {
      uStack_b8 = 0;
      uStack_b0 = 0;
      uStack_a8 = 0;
      FUN_1003c4100(&uStack_80,&uStack_b8);
      func_0x00010010e9f0(iStack_68,uStack_b8,uStack_b0);
      uStack_78 = 0;
      if (uStack_b8 != 0) {
        uStack_b0 = 0;
        qfree();
      }
    }
    if (uStack_80 != 0) {
      uStack_78 = 0;
      qfree();
    }
    return '\x01';
  }
  lStack_a0 = 0;
  lStack_98 = 0;
  uStack_90 = 0;
  if ((iStack_88 == -1) || (cVar4 = must_journal(), cVar4 == '\0')) {
    cStack_84 = '\0';
  }
  else {
    cStack_84 = '\x01';
  }
  puStackX_20 = (ulonglong *)(param_1 + 1);
  cStackX_8 = '\0';
  iVar10 = 0;
  iVar13 = 0;
  if (*plVar1 != 0) {
    lVar12 = 0;
    lVar9 = 0;
    do {
      puVar6 = (ulonglong *)(lVar9 * 0x10 + *param_1);
      puVar5 = (ulonglong *)(*param_2 + 8 + lVar12 * 0x10);
      if (*puVar5 <= *puVar6) {
        do {
          iVar13 = iVar13 + 1;
          lVar12 = lVar12 + 1;
          puVar5 = puVar5 + 2;
          if ((longlong)iVar13 == param_2[1]) {
            FUN_1003c3f40(&lStack_a0,(longlong)iVar10 * 0x10 + *param_1,param_1[1] * 0x10 + *param_1
                         );
            param_1[1] = param_1[1] - (param_1[1] * 0x10 + (longlong)iVar10 * -0x10 >> 4);
            param_1[3] = 0;
            if ((cStack_84 != '\0') && (lStack_98 != 0)) {
              uStack_b8 = 0;
              uStack_b0 = 0;
              uStack_a8 = 0;
              FUN_1003c4100(&lStack_a0,&uStack_b8);
              func_0x00010010e9f0(iStack_88,uStack_b8,uStack_b0);
              lStack_98 = 0;
              if (uStack_b8 != 0) {
                uStack_b0 = 0;
                qfree();
              }
            }
            cStackX_8 = '\x01';
            goto code_r0x0001003c50b5;
          }
        } while (*puVar5 <= *puVar6);
      }
      if (cStack_84 != '\0') {
        uStack_80 = *puVar6;
        uStack_78 = puVar6[1];
        uStack_70 = CONCAT71(uStack_70._1_7_,1);
        FUN_1003c4250(&lStack_a0,&uStack_80);
      }
      uStack_50 = puVar6[1];
      puStack_60 = (ulonglong *)(*param_2 + lVar12 * 0x10);
      uVar2 = *puStack_60;
      if (*puVar6 < uVar2) {
        if (uVar2 < uStack_50) {
          *puVar6 = uVar2;
          cStackX_8 = '\x01';
          goto code_r0x0001003c4ea1;
        }
        lStack_58 = lVar9;
        iVar3 = iVar10;
      }
      else {
code_r0x0001003c4ea1:
        lStack_58 = lVar9 + 1;
        iVar3 = iVar10 + 1;
        if (puStack_60[1] < uStack_50) {
          puVar6[1] = puStack_60[1];
          cStackX_8 = '\x01';
        }
      }
      if (cStack_84 != '\0') {
        uStack_80 = *puVar6;
        uStack_78 = puVar6[1];
        uStack_70 = uStack_70 & 0xffffffffffffff00;
        FUN_1003c4250(&lStack_a0,&uStack_80);
      }
      lVar7 = *param_1;
      puVar5 = (ulonglong *)(lVar7 + 8 + lVar9 * 0x10);
      if (*puVar5 <= *puStack_60) {
        do {
          iVar10 = iVar10 + 1;
          lVar9 = lVar9 + 1;
          puVar5 = puVar5 + 2;
          if ((longlong)iVar10 == *puStackX_20) break;
        } while (*puVar5 <= *puStack_60);
      }
      if (iVar3 < iVar10) {
        FUN_1003c3f40(&lStack_a0,(longlong)iVar3 * 0x10 + lVar7,(longlong)iVar10 * 0x10 + lVar7);
        lVar9 = *param_1;
        lVar11 = (longlong)iVar10 * 0x10 + lVar9;
        lVar7 = (longlong)iVar3 * 0x10 + lVar9;
        func_0x0001015f0dc6(lVar7,lVar11,(*puStackX_20 * 0x10 - lVar11) + lVar9 & 0xfffffffffffffff0
                           );
        *puStackX_20 = *puStackX_20 - (lVar11 - lVar7 >> 4);
        cStackX_8 = '\x01';
        lVar9 = lStack_58;
        iVar10 = iVar3;
      }
      else {
        uVar2 = puVar6[1];
        if (uVar2 < uStack_50) {
          uStack_b8 = uVar2;
          uStack_b0 = uStack_50;
          if ((ulonglong)param_1[2] < *puStackX_20 + 1) {
            lVar7 = qvector_reserve(param_1,lVar7,*puStackX_20 + 1,0x10);
            *param_1 = lVar7;
          }
          puVar8 = (undefined4 *)(((longlong)iVar10 + 1) * 0x10 + *param_1);
          func_0x0001015f0dc6(puVar8 + 4,puVar8,
                              (*puStackX_20 * 0x10 - (longlong)puVar8) + *param_1 &
                              0xfffffffffffffff0);
          *puVar8 = (undefined4)uStack_b8;
          puVar8[1] = uStack_b8._4_4_;
          puVar8[2] = (undefined4)uStack_b0;
          puVar8[3] = uStack_b0._4_4_;
          *puStackX_20 = *puStackX_20 + 1;
          if (cStack_84 != '\0') {
            uStack_78 = uStack_50;
            uStack_70 = uStack_70 & 0xffffffffffffff00;
            uStack_80 = uVar2;
            FUN_1003c4250(&lStack_a0,&uStack_80);
          }
        }
        iVar10 = iVar10 + 1;
        lVar9 = lVar9 + 1;
      }
    } while ((ulonglong)(longlong)iVar10 < *puStackX_20);
  }
  param_1[3] = 0;
  if (((cStackX_8 != '\0') && (cStack_84 != '\0')) && (lStack_98 != 0)) {
    uStack_b8 = 0;
    uStack_b0 = 0;
    uStack_a8 = 0;
    FUN_1003c4100(&lStack_a0,&uStack_b8);
    func_0x00010010e9f0(iStack_88,uStack_b8,uStack_b0);
    lStack_98 = 0;
    if (uStack_b8 != 0) {
      uStack_b0 = 0;
      qfree();
    }
  }
code_r0x0001003c50b5:
  if (lStack_a0 != 0) {
    lStack_98 = 0;
    qfree();
  }
  return cStackX_8;
}

