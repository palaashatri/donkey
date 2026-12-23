// requested: enable_numbered_types
// resolved: enable_numbered_types @ 100284f40


undefined8 enable_numbered_types(longlong param_1,byte param_2)

{
  longlong *plVar1;
  longlong *plVar2;
  longlong lVar3;
  char cVar4;
  undefined8 uVar5;
  longlong lStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  
                    /* 0x284f40  399  enable_numbered_types */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if (param_1 == 0) {
    param_1 = plVar1[1];
  }
  plVar2 = *(longlong **)(param_1 + 0x40);
  if (plVar2 == (longlong *)0x0) {
code_r0x000100284f80:
    uVar5 = 0;
  }
  else {
    if (param_2 != ((byte)(*(uint *)(plVar2 + 1) >> 1) & 1)) {
      if (param_2 == 0) {
        cVar4 = FUN_10027aec0(plVar1,param_1);
        if (cVar4 == '\0') goto code_r0x000100284f80;
      }
      else {
        FUN_10027a460(plVar2);
      }
      lVar3 = *plVar1;
      cVar4 = must_journal();
      if ((cVar4 != '\0') &&
         ((*plVar2 == 0 || (*plVar2 == *(longlong *)(*(longlong *)(lVar3 + 0x668) + 8))))) {
        lStack_28 = 0;
        uStack_20 = 0;
        uStack_18 = 0;
        FUN_10027f8c0(lVar3,&lStack_28,plVar2,param_2 << 3);
        func_0x00010010e9f0(0x92,lStack_28,uStack_20);
        if (lStack_28 != 0) {
          uStack_20 = 0;
          func_0x0001003afc60();
        }
      }
      *(uint *)(param_1 + 0x20) = *(uint *)(param_1 + 0x20) | 0x40;
    }
    uVar5 = 1;
  }
  return uVar5;
}

