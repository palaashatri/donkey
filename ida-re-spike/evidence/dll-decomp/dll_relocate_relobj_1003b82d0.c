// requested: relocate_relobj
// resolved: relocate_relobj @ 1003b82d0


undefined8 relocate_relobj(longlong *param_1,ulonglong param_2,char param_3)

{
  ulonglong uVar1;
  longlong lVar2;
  byte *pbVar3;
  ulonglong uVar4;
  uint uVar5;
  undefined8 uVar6;
  ulonglong *puVar7;
  int iVar8;
  longlong lVar9;
  byte *pbStackX_8;
  
                    /* 0x3b82d0  1555  relocate_relobj */
  if (param_1 == (longlong *)0x0) {
code_r0x0001003b8415:
    uVar6 = 0;
  }
  else {
    lVar2 = param_1[5];
    if (lVar2 != 0) {
      pbVar3 = (byte *)param_1[4];
      if ((((char)*pbVar3 < '\0') || (iVar8 = 1 << (*pbVar3 & 0xf), 8 < iVar8)) ||
         (param_1[1] + param_2 < param_2)) goto code_r0x0001003b8415;
      lVar9 = param_2 - param_1[3];
      if (lVar9 != 0) {
        pbStackX_8 = pbVar3 + 1;
        while (pbStackX_8 < pbVar3 + lVar2) {
          uVar5 = unpack_dd(&pbStackX_8,pbVar3 + lVar2);
          if ((uVar5 + iVar8 <= uVar5) || ((ulonglong)param_1[1] <= (ulonglong)(uVar5 + iVar8)))
          goto code_r0x0001003b8415;
          puVar7 = (ulonglong *)((ulonglong)uVar5 + *param_1);
          if (puVar7 != (ulonglong *)0x0) {
            if (param_3 != '\0') {
              swap_value(puVar7,puVar7,iVar8);
            }
            if (iVar8 == 1) {
              *(char *)puVar7 = (char)*puVar7 + (char)lVar9;
            }
            else if (iVar8 == 2) {
              *(short *)puVar7 = (short)*puVar7 + (short)lVar9;
            }
            else if (iVar8 == 4) {
              *(int *)puVar7 = (int)*puVar7 + (int)lVar9;
            }
            else if (iVar8 == 8) {
              *puVar7 = *puVar7 + lVar9;
            }
            else if (iVar8 == 0x10) {
              uVar4 = *puVar7;
              uVar1 = uVar4 + lVar9;
              *puVar7 = uVar1;
              if (lVar9 < 1) {
                if ((lVar9 < 0) && (uVar4 < uVar1)) {
                  puVar7[1] = puVar7[1] - 1;
                }
              }
              else if (uVar1 < uVar4) {
                puVar7[1] = puVar7[1] + 1;
              }
            }
            if (param_3 != '\0') {
              swap_value(puVar7,puVar7,iVar8);
            }
          }
        }
        param_1[3] = param_2;
      }
    }
    uVar6 = 1;
  }
  return uVar6;
}

