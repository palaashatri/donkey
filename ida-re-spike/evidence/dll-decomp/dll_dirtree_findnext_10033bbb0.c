// requested: dirtree_findnext
// resolved: dirtree_findnext @ 10033bbb0


undefined8 dirtree_findnext(longlong *param_1,undefined8 *param_2)

{
  undefined8 uVar1;
  char cVar2;
  longlong lVar3;
  undefined *puVar4;
  undefined *puVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong lVar8;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
  if ((ulonglong)param_2[3] < (ulonglong)param_1[7]) {
    lVar6 = param_2[3] * 0xc0 + param_1[6];
    param_2[4] = param_2[4] + 1;
    uVar7 = param_2[4];
    if (uVar7 < *(ulonglong *)(lVar6 + 0x20)) {
      lVar8 = uVar7 * 9;
      do {
        lVar3 = *(longlong *)(lVar6 + 0x18);
        if (*(char *)(lVar3 + 8 + lVar8) == '\0') {
          uVar1 = *(undefined8 *)(lVar3 + lVar8);
          puStack_48 = (undefined *)0x0;
          lStack_40 = 0;
          uStack_38 = 0;
          cVar2 = (**(code **)(*(longlong *)param_1[5] + 8))
                            ((longlong *)param_1[5],&puStack_48,uVar1,0);
          if (cVar2 != '\0') {
            puVar5 = &UNK_10198c24b;
            if (param_2[1] != 0) {
              puVar5 = (undefined *)*param_2;
            }
            puVar4 = &UNK_10198c24b;
            if (lStack_40 != 0) {
              puVar4 = puStack_48;
            }
            cVar2 = func_0x0001003b4900(puVar4,puVar5);
            if (puStack_48 != (undefined *)0x0) {
              lStack_40 = 0;
              func_0x0001003afc60();
            }
            goto code_r0x000100336b78;
          }
          (**(code **)(*param_1 + 0x68))(param_1,param_2[3],uVar7,uVar1,0);
          lVar3 = lVar8 + *(longlong *)(lVar6 + 0x18);
          func_0x0001015f0dc6(lVar3,lVar3 + 9,
                              (((*(longlong *)(lVar6 + 0x20) * 9 - lVar3) +
                               *(longlong *)(lVar6 + 0x18)) / 9 + -1) * 9);
          *(longlong *)(lVar6 + 0x20) = *(longlong *)(lVar6 + 0x20) + -1;
          if (puStack_48 != (undefined *)0x0) {
            lStack_40 = 0;
            func_0x0001003afc60();
          }
        }
        else {
          puVar5 = &UNK_10198c24b;
          if (param_2[1] != 0) {
            puVar5 = (undefined *)*param_2;
          }
          lVar3 = *(longlong *)(lVar3 + lVar8) * 0xc0;
          if (*(longlong *)(lVar3 + 8 + param_1[6]) == 0) {
            cVar2 = func_0x0001003b4900(&UNK_10198c24b,puVar5);
          }
          else {
            cVar2 = func_0x0001003b4900(*(undefined8 *)(lVar3 + param_1[6]),puVar5);
          }
code_r0x000100336b78:
          if (cVar2 != '\0') {
            param_2[4] = uVar7;
            return 1;
          }
          uVar7 = uVar7 + 1;
          lVar8 = lVar8 + 9;
        }
      } while (uVar7 < *(ulonglong *)(lVar6 + 0x20));
    }
  }
  return 0;
}

