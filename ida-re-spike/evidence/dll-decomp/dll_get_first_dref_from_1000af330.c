// requested: get_first_dref_from
// resolved: get_first_dref_from @ 1000af330


longlong get_first_dref_from(ulonglong param_1)

{
  undefined8 *puVar1;
  longlong *plVar2;
  longlong lVar3;
  undefined1 uVar4;
  longlong *plVar5;
  longlong lVar6;
  longlong *plVar7;
  longlong *plVar8;
  undefined8 uStackX_10;
  
                    /* 0xaf330  610  get_first_dref_from */
  lVar3 = lRam0000000101fddb40;
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (*(char *)((longlong)puVar1 + 0x731) == '\0') {
    uStackX_10 = FUN_10006ac40(puVar1,param_1);
    lVar6 = func_0x000100363970(&uStackX_10,*puVar1,100);
    if (lVar6 != -1) {
      uVar4 = func_0x000100363820(&uStackX_10,*puVar1,lVar6,0x1064);
      lVar6 = FUN_100074370(puVar1,lVar6);
code_r0x0001000af402:
      if (lVar6 == -1) {
        return -1;
      }
      *(undefined1 *)(*(longlong *)(lVar3 + 0x668) + 0x730) = uVar4;
      return lVar6;
    }
  }
  else {
    plVar2 = (longlong *)puVar1[0xc3];
    plVar5 = (longlong *)plVar2[1];
    plVar8 = plVar2;
    if (*(char *)((longlong)plVar5 + 0x19) == '\0') {
      do {
        plVar7 = plVar5 + 2;
        if (param_1 <= (ulonglong)plVar5[4]) {
          plVar7 = plVar5;
          plVar8 = plVar5;
        }
        plVar5 = (longlong *)*plVar7;
      } while (*(char *)((longlong)plVar5 + 0x19) == '\0');
      if ((plVar8 != plVar2) && ((ulonglong)plVar8[4] < param_1 + 1)) {
        lVar6 = plVar8[5];
        uVar4 = (undefined1)plVar8[6];
        goto code_r0x0001000af402;
      }
    }
  }
  return -1;
}

