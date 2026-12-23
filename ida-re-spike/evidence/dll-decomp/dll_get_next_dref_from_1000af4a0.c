// requested: get_next_dref_from
// resolved: get_next_dref_from @ 1000af4a0


longlong get_next_dref_from(ulonglong param_1,ulonglong param_2)

{
  undefined8 *puVar1;
  longlong lVar2;
  undefined1 uVar3;
  undefined8 *puVar4;
  undefined8 *puVar5;
  longlong lVar6;
  longlong lVar7;
  undefined8 *puVar8;
  undefined8 uStackX_10;
  
                    /* 0xaf4a0  704  get_next_dref_from */
  lVar2 = lRam0000000101fddb40;
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (*(char *)((longlong)puVar1 + 0x731) == '\0') {
    uStackX_10 = FUN_10006ac40(puVar1);
    lVar6 = func_0x000100363990(&uStackX_10,*puVar1,param_2,100);
    if (lVar6 != -1) {
      lVar7 = FUN_100074370(puVar1,lVar6);
      uVar3 = func_0x000100363820(&uStackX_10,*puVar1,lVar6,0x1064);
code_r0x0001000af57a:
      if (lVar7 != -1) {
        *(undefined1 *)(*(longlong *)(lVar2 + 0x668) + 0x730) = uVar3;
      }
      return lVar7;
    }
  }
  else {
    puVar1 = (undefined8 *)puVar1[0xc3];
    puVar4 = (undefined8 *)puVar1[1];
    puVar8 = puVar1;
    if (*(char *)((longlong)puVar1[1] + 0x19) == '\0') {
      do {
        if ((param_1 < (ulonglong)puVar4[4]) ||
           ((param_1 <= (ulonglong)puVar4[4] && (param_2 < (ulonglong)puVar4[5])))) {
          puVar5 = (undefined8 *)*puVar4;
          puVar8 = puVar4;
        }
        else {
          puVar5 = (undefined8 *)puVar4[2];
        }
        puVar4 = puVar5;
      } while (*(char *)((longlong)puVar5 + 0x19) == '\0');
      if ((puVar8 != puVar1) && ((ulonglong)puVar8[4] < param_1 + 1)) {
        lVar7 = puVar8[5];
        uVar3 = *(undefined1 *)(puVar8 + 6);
        goto code_r0x0001000af57a;
      }
    }
  }
  return -1;
}

