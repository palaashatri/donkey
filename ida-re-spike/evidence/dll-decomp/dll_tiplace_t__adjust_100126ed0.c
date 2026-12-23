// requested: tiplace_t__adjust
// resolved: tiplace_t__adjust @ 100126ed0


void tiplace_t__adjust(longlong param_1,longlong *param_2)

{
  code *pcVar1;
  char cVar2;
  int iVar3;
  uint uVar4;
  longlong lVar5;
  uint uVar6;
  ulonglong uVar7;
  ulonglong uStackX_10;
  
                    /* 0x126ed0  1779  tiplace_t__adjust */
  if ((param_2[2] == 0) && (iVar3 = (**(code **)(*param_2 + 0x18))(param_2), iVar3 == 0)) {
code_r0x000100126f6d:
    *(undefined4 *)(param_1 + 0x10) = 0;
    *(undefined4 *)(param_1 + 8) = 0;
  }
  else {
    uVar6 = *(uint *)(param_1 + 0x10);
    uVar7 = (ulonglong)uVar6;
    if (param_2[2] == 0) {
      uVar4 = (**(code **)(*param_2 + 0x18))(param_2);
      if (uVar6 <= uVar4) {
        lVar5 = uVar7 - 1;
        goto code_r0x000100126f3c;
      }
code_r0x000100126f4a:
      if (param_2[2] == 0) {
        iVar3 = (**(code **)(*param_2 + 0x18))(param_2);
        uVar6 = (uint)(iVar3 != 0);
      }
      else {
        uVar6 = *(uint *)param_2[1];
      }
      if (uVar6 == 0) goto code_r0x000100126f6d;
      *(uint *)(param_1 + 0x10) = uVar6;
      *(undefined8 *)(param_1 + 0x18) = 0xfffffffffffffffe;
      *(undefined4 *)(param_1 + 8) = 0xffffffff;
    }
    else {
      if (uVar7 < (ulonglong)param_2[5]) {
        lVar5 = (longlong)*(int *)(param_2[4] + uVar7 * 4);
      }
      else {
        lVar5 = -1;
      }
code_r0x000100126f3c:
      if (lVar5 < 0) goto code_r0x000100126f4a;
    }
    if (*(int *)(param_1 + 0x10) == 0) {
      if (under_debugger == '\0') {
        interr(0xbb1);
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    if (0xfffffffffffffffd < *(ulonglong *)(param_1 + 0x18)) {
      return;
    }
    lVar5 = FUN_100123a30(param_2,*(int *)(param_1 + 0x10),1);
    if ((lVar5 != 0) && (cVar2 = FUN_100123cc0(lVar5,&uStackX_10), cVar2 != '\0')) {
      if (uStackX_10 < *(ulonglong *)(param_1 + 0x18)) {
        *(ulonglong *)(param_1 + 0x18) = uStackX_10;
        return;
      }
      return;
    }
  }
  *(undefined8 *)(param_1 + 0x18) = 0xfffffffffffffffe;
  return;
}

