// requested: get_tinfo
// resolved: get_tinfo @ 100204790


undefined8 get_tinfo(undefined8 *param_1,ulonglong param_2)

{
  longlong *plVar1;
  longlong *plVar2;
  char cVar3;
  byte bVar4;
  longlong *plVar5;
  longlong lVar6;
  undefined8 uVar7;
  longlong *plVar8;
  ulonglong uStack_a8;
  ulonglong uStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  longlong lStack_88;
  ulonglong uStack_80;
  undefined8 uStack_78;
  longlong lStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  undefined8 uStack_28;
  undefined4 uStack_20;
  undefined8 uStack_18;
  undefined1 uStack_10;
  
                    /* 0x204790  812  get_tinfo */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  plVar1 = *(longlong **)(*(longlong *)(*plVar2 + 0x6f8) + 8);
  plVar5 = (longlong *)plVar1[1];
  cVar3 = *(char *)((longlong)plVar5 + 0x19);
  plVar8 = plVar1;
  while (cVar3 == '\0') {
    if ((ulonglong)plVar5[4] < param_2) {
      plVar5 = plVar5 + 2;
    }
    else {
      plVar8 = plVar5;
    }
    plVar5 = (longlong *)*plVar5;
    cVar3 = *(char *)((longlong)plVar5 + 0x19);
  }
  if (((*(char *)((longlong)plVar8 + 0x19) == '\0') && ((ulonglong)plVar8[4] <= param_2)) &&
     (plVar8 != plVar1)) {
    if (param_1 != (undefined8 *)0x0) {
      copy_tinfo_t(param_1,plVar8 + 5);
    }
    return 1;
  }
  uStack_a8 = 0;
  uStack_a0 = 0;
  FUN_1001da150(*plVar2,0x1a,&uStack_a8,0x10);
  if (((param_2 < uStack_a8) || (uStack_a0 <= param_2)) ||
     (cVar3 = func_0x0001001f5720(plVar2), cVar3 != '\0')) {
code_r0x000100203a8f:
    uVar7 = 0;
  }
  else {
    uStack_98 = 0;
    uStack_90 = 0;
    lStack_88 = 0;
    uStack_80 = 0;
    uStack_78 = 0;
    lStack_70 = 0;
    uStack_68 = 0;
    uStack_60 = 0;
    uStack_58 = 0;
    uStack_50 = 0;
    uStack_28 = 1;
    uStack_20 = 0xffffffff;
    uStack_18 = 0;
    uStack_10 = 0;
    lVar6 = FUN_1001f9190(plVar2,0,&uStack_98,param_2);
    if (((lVar6 == -1) || (uStack_80 < 2)) ||
       (bVar4 = get_tinfo_property(uStack_58,2), (bVar4 & 0xf) == 0xe)) {
      cVar3 = FUN_1001f8e10(plVar2,param_1,param_2);
      if (cVar3 == '\0') {
        clear_tinfo_t(&uStack_58);
        if (lStack_70 != 0) {
          uStack_68 = 0;
          func_0x0001003afc60();
          lStack_70 = 0;
          uStack_60 = 0;
        }
        if (lStack_88 != 0) {
          uStack_80 = 0;
          func_0x0001003afc60();
        }
        goto code_r0x000100203a8f;
      }
    }
    else {
      uVar7 = *param_1;
      *param_1 = uStack_58;
      uStack_58 = uVar7;
    }
    clear_tinfo_t(&uStack_58);
    if (lStack_70 != 0) {
      uStack_68 = 0;
      func_0x0001003afc60();
      lStack_70 = 0;
      uStack_60 = 0;
    }
    if (lStack_88 != 0) {
      uStack_80 = 0;
      func_0x0001003afc60();
    }
    uVar7 = 1;
  }
  return uVar7;
}

