// requested: get_license_manager
// resolved: get_license_manager @ 100060390


longlong * get_license_manager(void)

{
  code *pcVar1;
  char cVar2;
  int iVar3;
  longlong *plVar4;
  undefined *puVar5;
  undefined8 *puVar6;
  undefined8 *puVar7;
  longlong lVar8;
  longlong lVar9;
  undefined8 *puStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x60390  677  get_license_manager */
  if (lRam0000000101fddb00 == 0) {
    if (under_debugger == '\0') {
      interr(0xcb4);
      pcVar1 = (code *)swi(3);
      plVar4 = (longlong *)(*pcVar1)();
      return plVar4;
    }
    pcVar1 = (code *)swi(3);
    plVar4 = (longlong *)(*pcVar1)();
    return plVar4;
  }
  if (plRam0000000101fddb08 == (longlong *)0x0) {
    plRam0000000101fddb08 = (longlong *)new_license_manager();
    cVar2 = (**(code **)(*plRam0000000101fddb08 + 0x10))(plRam0000000101fddb08,0x101f6c678,0);
    if (cVar2 == '\0') {
      if (under_debugger == '\0') {
        interr(0xc3a);
        pcVar1 = (code *)swi(3);
        plVar4 = (longlong *)(*pcVar1)();
        return plVar4;
      }
      pcVar1 = (code *)swi(3);
      plVar4 = (longlong *)(*pcVar1)();
      return plVar4;
    }
    (**(code **)(*plRam0000000101fddb08 + 0x28))(plRam0000000101fddb08,0x101f6c650,0);
    puStack_28 = (undefined8 *)0x0;
    lStack_20 = 0;
    uStack_18 = 0;
    iVar3 = get_ida_subdirs(&puStack_28,0,4);
    if (0 < iVar3) {
      puVar7 = puStack_28 + lStack_20 * 3;
      for (puVar6 = puStack_28; puVar6 != puVar7; puVar6 = puVar6 + 3) {
        puVar5 = &UNK_10198c24b;
        if (puVar6[1] != 0) {
          puVar5 = (undefined *)*puVar6;
        }
        (**(code **)(*plRam0000000101fddb08 + 8))(plRam0000000101fddb08,puVar5);
      }
    }
    if (puStack_28 != (undefined8 *)0x0) {
      puVar7 = puStack_28;
      if (lStack_20 != 0) {
        lVar9 = 0;
        lVar8 = lStack_20;
        do {
          plVar4 = (longlong *)(lVar9 + (longlong)puVar7);
          if (*plVar4 != 0) {
            plVar4[1] = 0;
            func_0x0001003afc60();
            *plVar4 = 0;
            plVar4[2] = 0;
            puVar7 = puStack_28;
          }
          lVar9 = lVar9 + 0x18;
          lVar8 = lVar8 + -1;
        } while (lVar8 != 0);
      }
      lStack_20 = 0;
      func_0x0001003afc60(puVar7);
    }
  }
  return plRam0000000101fddb08;
}

