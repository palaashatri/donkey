// requested: del_dref
// resolved: del_dref @ 1000af310


void del_dref(ulonglong param_1,ulonglong param_2)

{
  undefined8 *puVar1;
  char cVar2;
  longlong lVar3;
  longlong *plVar4;
  longlong *plVar5;
  undefined8 uVar6;
  undefined8 uVar7;
  longlong *plVar8;
  longlong *plVar9;
  undefined8 uStackX_18;
  ulonglong uStack_28;
  ulonglong uStack_20;
  undefined8 uStack_18;
  undefined1 uStack_10;
  
                    /* 0xaf310  279  del_dref */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  lVar3 = FUN_10004bce0(0x42);
  if (-1 < lVar3) {
    if (param_1 == puVar1[0xe0]) {
      plVar8 = (longlong *)puVar1[0xe4];
      plVar4 = (longlong *)plVar8[1];
      cVar2 = *(char *)((longlong)plVar4 + 0x19);
      plVar9 = plVar8;
      plVar5 = plVar4;
      while (cVar2 == '\0') {
        if ((ulonglong)plVar5[4] < param_2) {
          plVar5 = plVar5 + 2;
        }
        else {
          if ((*(char *)((longlong)plVar8 + 0x19) != '\0') && (param_2 < (ulonglong)plVar5[4])) {
            plVar8 = plVar5;
          }
          plVar9 = plVar5;
        }
        plVar5 = (longlong *)*plVar5;
        cVar2 = *(char *)((longlong)plVar5 + 0x19);
      }
      if (*(char *)((longlong)plVar8 + 0x19) == '\0') {
        plVar4 = (longlong *)*plVar8;
      }
      cVar2 = *(char *)((longlong)plVar4 + 0x19);
      while (cVar2 == '\0') {
        if (param_2 < (ulonglong)plVar4[4]) {
          plVar5 = (longlong *)*plVar4;
          plVar8 = plVar4;
        }
        else {
          plVar5 = (longlong *)plVar4[2];
        }
        plVar4 = plVar5;
        cVar2 = *(char *)((longlong)plVar5 + 0x19);
      }
      FUN_1000ab560(puVar1 + 0xe4,plVar9,plVar8);
    }
    if (*(char *)((longlong)puVar1 + 0x731) != '\0') {
      uStack_28 = param_1;
      uStack_20 = param_2;
      FUN_1000aad90(puVar1 + 0xbc,&uStack_28,0x1a);
      uStack_28 = param_2;
      uStack_20 = param_1;
      FUN_1000aad90(puVar1 + 0xc5,&uStack_28,0x1c);
    }
    uVar6 = FUN_10006ac40(puVar1,param_1);
    uVar7 = FUN_10006ac40(puVar1,param_2);
    uStackX_18 = uVar6;
    func_0x000100363930(&uStackX_18,*puVar1,uVar7,0x1064);
    uStackX_18 = uVar7;
    func_0x000100363930(&uStackX_18,*puVar1,uVar6,0x1044);
    uStack_18 = 0xffffffffffffffff;
    uStack_10 = 0;
    cVar2 = FUN_1000b2c10(puVar1,&uStack_18,param_2);
    if ((cVar2 == '\0') && (cVar2 = FUN_1000ad020(puVar1,&uStack_18,param_2), cVar2 == '\0')) {
      FUN_1000673e0(puVar1,param_2);
    }
  }
  return;
}

