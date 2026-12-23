// requested: set_moved_jpt
// resolved: set_moved_jpt @ 100148620


undefined8
set_moved_jpt(longlong *param_1,longlong param_2,undefined8 *param_3,longlong *param_4,byte param_5,
             byte param_6)

{
  undefined8 uVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  char cVar4;
  byte bVar5;
  undefined8 *puVar6;
  longlong lVar7;
  ulonglong uVar8;
  undefined8 uVar9;
  
                    /* 0x148620  1657  set_moved_jpt */
  if (param_5 == 10) {
    param_5 = *(byte *)(param_2 + 5);
  }
  if (((char)param_1[1] != '\0') && (*(char *)(param_2 + 1) == '\x01')) {
    if (param_5 == 2) {
      param_5 = 7;
    }
  }
  if (param_6 == 10) {
    param_6 = *(byte *)((longlong)param_3 + 5);
  }
  uVar9 = 0;
  uVar8 = 0;
  if (param_4[1] != 0) {
    lVar7 = 0;
    do {
      cVar4 = (**(code **)(*param_1 + 8))(param_1,*param_4 + lVar7,param_2);
      if (cVar4 != '\0') {
        puVar6 = (undefined8 *)(*param_4 + lVar7);
        bVar5 = *(byte *)((longlong)puVar6 + 5);
        if (param_5 < 0xfa) {
          if (bVar5 < 0xfa) goto code_r0x0001001486d1;
code_r0x0001001486d6:
          uVar9 = param_3[4];
          uVar1 = param_3[1];
          uVar2 = param_3[2];
          uVar3 = param_3[3];
          *puVar6 = *param_3;
          puVar6[1] = uVar1;
          puVar6[2] = uVar2;
          puVar6[3] = uVar3;
          puVar6[4] = uVar9;
          if (param_6 < 0xfa) {
            if (bVar5 < 0xfa) {
              if (param_6 < bVar5) goto code_r0x000100148714;
              *(byte *)(lVar7 + 5 + *param_4) = bVar5;
              goto code_r0x000100148725;
            }
          }
          else if ((bVar5 < 0xfa) || (param_6 < bVar5)) {
code_r0x000100148714:
            bVar5 = param_6;
          }
          *(byte *)(lVar7 + 5 + *param_4) = bVar5;
        }
        else {
          if (0xf9 < bVar5) {
code_r0x0001001486d1:
            if (bVar5 <= param_5) goto code_r0x0001001486d6;
          }
          *(undefined1 *)((longlong)puVar6 + 1) = 0;
        }
code_r0x000100148725:
        uVar9 = 1;
      }
      uVar8 = uVar8 + 1;
      lVar7 = lVar7 + 0x28;
    } while (uVar8 < (ulonglong)param_4[1]);
  }
  return uVar9;
}

