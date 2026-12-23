// requested: udt_type_data_t__get_best_fit_member
// resolved: udt_type_data_t__get_best_fit_member @ 1000e3290


longlong udt_type_data_t__get_best_fit_member(longlong *param_1,ulonglong param_2)

{
  undefined8 *puVar1;
  longlong lVar2;
  undefined8 uVar3;
  code *pcVar4;
  char cVar5;
  byte bVar6;
  int iVar7;
  byte *pbVar8;
  longlong lVar9;
  byte *pbVar10;
  ulonglong uVar11;
  undefined4 auStackX_10 [2];
  undefined1 auStackX_18 [16];
  ulonglong auStack_b8 [14];
  undefined8 uStack_48;
  undefined4 uStack_40;
  undefined8 uStack_38;
  undefined1 uStack_30;
  
                    /* 0xe3290  1813  udt_type_data_t__get_best_fit_member */
  lVar9 = -1;
  if (-1 < (longlong)param_2) {
    auStack_b8[1] = 0;
    auStack_b8[2] = 0;
    auStack_b8[3] = 0;
    auStack_b8[4] = 0;
    auStack_b8[5] = 0;
    auStack_b8[6] = 0;
    auStack_b8[7] = 0;
    auStack_b8[8] = 0;
    auStack_b8[9] = 0;
    uStack_48 = 1;
    uStack_40 = 0xffffffff;
    uStack_38 = 0;
    uStack_30 = 0;
    auStackX_10[0] = 0;
    auStack_b8[0] = param_2 * 8;
    iVar7 = FUN_1000c7330(*(undefined8 *)(lRam0000000101fddb40 + 0x668),auStack_b8,auStackX_18,
                          auStackX_10,param_1);
    if (iVar7 < 0) {
      cVar5 = FUN_10002ff50(param_1);
      if (cVar5 == '\0') {
        lVar9 = (longlong)iVar7;
        if (param_1[3] != 0) {
          auStack_b8[0] = param_2 % (ulonglong)param_1[3] << 3;
          auStackX_10[0] = 0;
          iVar7 = FUN_1000c7330(*(undefined8 *)(lRam0000000101fddb40 + 0x668),auStack_b8,auStackX_18
                                ,auStackX_10,param_1);
          lVar9 = (longlong)iVar7;
        }
      }
      else {
        lVar9 = -1;
        if (*(ulonglong *)(*param_1 + (param_1[1] + -1) * 0x90) <= param_2 * 8) {
          lVar9 = param_1[1] + -1;
        }
      }
    }
    else {
      pbVar8 = (byte *)*param_1;
      pbVar10 = pbVar8 + (longlong)iVar7 * 0x90;
      if (pbVar10 != pbVar8) {
        do {
          if ((*pbVar10 & 7) == 0) break;
          bVar6 = FUN_1000d3090(*(undefined8 *)(lRam0000000101fddb40 + 0x668),
                                *(undefined8 *)(pbVar10 + 0x40),2,0,0,0,0);
          if ((bVar6 & 0xf) != 0xe) {
            if (under_debugger != '\0') {
              pcVar4 = (code *)swi(3);
              lVar9 = (*pcVar4)();
              return lVar9;
            }
            interr(0xbd7);
            goto code_r0x0001000e34fa;
          }
          pbVar10 = pbVar10 + -0x90;
          pbVar8 = (byte *)*param_1;
        } while (pbVar10 != pbVar8);
      }
      lVar9 = ((longlong)pbVar10 - (longlong)pbVar8) / 0x12 +
              ((longlong)pbVar10 - (longlong)pbVar8 >> 0x3f);
      lVar9 = (lVar9 >> 3) - (lVar9 >> 0x3f);
    }
    uVar11 = auStack_b8[8];
    if (auStack_b8[8] != 0) {
      puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
      auStack_b8[8] = 0;
      if (0xff < uVar11) {
        uVar11 = uVar11 >> 9;
        if ((uVar11 < (ulonglong)puVar1[0xb]) &&
           (lVar2 = *(longlong *)(puVar1[10] + uVar11 * 8), lVar2 != 0)) {
          if ((*(int *)(lVar2 + 0x40) == 0) && (*(int *)(puVar1 + 8) == 0)) {
            if (under_debugger == '\0') {
              interr(0x36e);
              pcVar4 = (code *)swi(3);
              lVar9 = (*pcVar4)();
              return lVar9;
            }
            pcVar4 = (code *)swi(3);
            lVar9 = (*pcVar4)();
            return lVar9;
          }
          uVar3 = *puVar1;
          iVar7 = *(int *)(lVar2 + 0x40) + -1;
          *(int *)(lVar2 + 0x40) = iVar7;
          if (iVar7 == 0) {
            FUN_1000dbc70(lVar2,uVar3);
          }
        }
        else if ((*(char *)((longlong)puVar1 + 0x46) == '\0') && (*(int *)(puVar1 + 8) == 0)) {
code_r0x0001000e34fa:
          if (under_debugger == '\0') {
            interr(0x396);
            pcVar4 = (code *)swi(3);
            lVar9 = (*pcVar4)();
            return lVar9;
          }
          pcVar4 = (code *)swi(3);
          lVar9 = (*pcVar4)();
          return lVar9;
        }
      }
    }
    if (auStack_b8[5] != 0) {
      auStack_b8[6] = 0;
      qfree();
      auStack_b8[5] = 0;
      auStack_b8[7] = 0;
    }
    if (auStack_b8[2] != 0) {
      auStack_b8[3] = 0;
      qfree();
    }
  }
  return lVar9;
}

