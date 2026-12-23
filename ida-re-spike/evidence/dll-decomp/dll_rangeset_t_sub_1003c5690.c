// requested: rangeset_t_sub
// resolved: rangeset_t_sub @ 1003c5690


ulonglong rangeset_t_sub(longlong *param_1,ulonglong *param_2)

{
  ulonglong uVar1;
  char cVar2;
  int iVar3;
  int iVar4;
  ulonglong uVar5;
  longlong lVar6;
  ulonglong *puVar7;
  longlong lVar8;
  longlong lVar9;
  ulonglong uStack_58;
  ulonglong uStack_50;
  ulonglong uStack_48;
  longlong lStack_40;
  longlong lStack_38;
  undefined8 uStack_30;
  int iStack_28;
  char cStack_24;
  
                    /* 0x3c5690  1487  rangeset_t_sub */
  if (param_2[1] <= *param_2) {
    return param_2[1] & 0xffffffffffffff00;
  }
  iStack_28 = (int)param_1[4];
  lStack_40 = 0;
  lStack_38 = 0;
  uStack_30 = 0;
  if (iStack_28 == -1) {
code_r0x0001003c56ea:
    cStack_24 = '\0';
  }
  else {
    cVar2 = must_journal();
    cStack_24 = '\x01';
    if (cVar2 == '\0') goto code_r0x0001003c56ea;
  }
  uVar5 = 0;
  if (param_1[1] != 0) {
    puVar7 = (ulonglong *)*param_1;
    do {
      uVar1 = puVar7[1];
      if (*param_2 < uVar1) {
        if (*puVar7 < param_2[1]) {
          if (*puVar7 < *param_2) {
            if (cStack_24 != '\0') {
              uStack_58 = *puVar7;
              uStack_50 = puVar7[1];
              uStack_48 = CONCAT71(uStack_48._1_7_,1);
              FUN_1003c4250(&lStack_40,&uStack_58);
            }
            puVar7[1] = *param_2;
            if (cStack_24 != '\0') {
              uStack_58 = *puVar7;
              uStack_50 = puVar7[1];
              uStack_48 = uStack_48 & 0xffffffffffffff00;
              FUN_1003c4250(&lStack_40,&uStack_58);
            }
            if (param_2[1] < uVar1) {
              uStack_58 = param_2[1];
              uStack_50 = uVar1;
              FUN_1003c3af0(param_1,&uStack_58,&lStack_40);
              uVar5 = (ulonglong)((int)uVar5 + 1);
            }
          }
          else if (param_2[1] < uVar1) {
            if (cStack_24 != '\0') {
              uStack_58 = *puVar7;
              uStack_50 = puVar7[1];
              uStack_48 = CONCAT71(uStack_48._1_7_,1);
              FUN_1003c4250(&lStack_40,&uStack_58);
            }
            *puVar7 = param_2[1];
            if (cStack_24 != '\0') {
              uStack_58 = *puVar7;
              uStack_50 = puVar7[1];
              uStack_48 = uStack_48 & 0xffffffffffffff00;
              FUN_1003c4250(&lStack_40,&uStack_58);
            }
          }
          else {
            uVar5 = (ulonglong)((int)uVar5 - 1);
          }
          iVar3 = (int)uVar5;
          iVar4 = iVar3 + 1;
          if ((ulonglong)param_1[1] <= (ulonglong)(longlong)iVar4) goto code_r0x0001003c5918;
          lVar8 = (longlong)iVar4 << 4;
          goto code_r0x0001003c5830;
        }
        break;
      }
      uVar5 = uVar5 + 1;
      puVar7 = puVar7 + 2;
    } while (uVar5 < (ulonglong)param_1[1]);
  }
  uVar5 = 0;
code_r0x0001003c5717:
  if (lStack_40 != 0) {
    lStack_38 = 0;
    qfree();
  }
  return uVar5;
code_r0x0001003c5830:
  lVar6 = *param_1;
  if (param_2[1] <= *(ulonglong *)(lVar8 + lVar6)) goto code_r0x0001003c58d0;
  if (param_2[1] < *(ulonglong *)(lVar8 + 8 + lVar6)) {
    if (cStack_24 != '\0') {
      puVar7 = (ulonglong *)(lVar6 + (longlong)iVar4 * 0x10);
      uStack_58 = *puVar7;
      uStack_50 = puVar7[1];
      uStack_48 = CONCAT71(uStack_48._1_7_,1);
      FUN_1003c4250(&lStack_40,&uStack_58);
    }
    *(ulonglong *)(*param_1 + (longlong)iVar4 * 0x10) = param_2[1];
    if (cStack_24 != '\0') {
      puVar7 = (ulonglong *)(*param_1 + (longlong)iVar4 * 0x10);
      uStack_58 = *puVar7;
      uStack_50 = puVar7[1];
      uStack_48 = uStack_48 & 0xffffffffffffff00;
      FUN_1003c4250(&lStack_40,&uStack_58);
    }
    goto code_r0x0001003c58d0;
  }
  if (cStack_24 != '\0') {
    uStack_58 = *(ulonglong *)(lVar8 + lVar6);
    uStack_50 = ((ulonglong *)(lVar8 + lVar6))[1];
    uStack_48 = CONCAT71(uStack_48._1_7_,1);
    FUN_1003c4250(&lStack_40,&uStack_58);
  }
  iVar4 = iVar4 + 1;
  lVar8 = lVar8 + 0x10;
  if ((ulonglong)param_1[1] <= (ulonglong)(longlong)iVar4) goto code_r0x0001003c58d0;
  goto code_r0x0001003c5830;
code_r0x0001003c58d0:
  if (iVar3 + 1 != iVar4) {
    lVar8 = *param_1;
    lVar9 = (longlong)iVar4 * 0x10 + lVar8;
    lVar6 = ((longlong)iVar3 + 1) * 0x10 + lVar8;
    func_0x0001015f0dc6(lVar6,lVar9,(param_1[1] * 0x10 - lVar9) + lVar8 & 0xfffffffffffffff0);
    param_1[1] = param_1[1] - (lVar9 - lVar6 >> 4);
  }
code_r0x0001003c5918:
  param_1[3] = 0;
  if ((cStack_24 != '\0') && (lStack_38 != 0)) {
    uStack_58 = 0;
    uStack_50 = 0;
    uStack_48 = 0;
    FUN_1003c4100(&lStack_40,&uStack_58);
    func_0x00010010e9f0(iStack_28,uStack_58,uStack_50);
    lStack_38 = 0;
    if (uStack_58 != 0) {
      uStack_50 = 0;
      qfree();
    }
  }
  uVar5 = 1;
  goto code_r0x0001003c5717;
}

