// requested: netnode_valstr
// resolved: netnode_valstr @ 100364970


ulonglong netnode_valstr(longlong param_1,char *param_2,ulonglong param_3)

{
  char cVar1;
  longlong *plVar2;
  code *pcVar3;
  ulonglong uVar4;
  longlong lVar5;
  ushort *puVar6;
  int iVar7;
  uint uVar8;
  ulonglong uVar9;
  
                    /* 0x364970  1224  netnode_valstr */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    return 0xffffffffffffffff;
  }
  if (plVar2[1] == 0) {
    *(undefined2 *)((longlong)plVar2 + 0x35) = 10;
    lVar5 = func_0x0001003b3bd0(param_1);
    plVar2[7] = lVar5;
    *(undefined1 *)(plVar2 + 8) = 0x56;
  }
  else {
    uVar8 = (uint)param_1;
    *(undefined2 *)((longlong)plVar2 + 0x35) = 6;
    *(uint *)(plVar2 + 7) =
         uVar8 >> 0x18 | (uVar8 & 0xff0000) >> 8 | (uVar8 & 0xff00) << 8 | uVar8 << 0x18;
    *(undefined1 *)((longlong)plVar2 + 0x3c) = 0x56;
  }
  lVar5 = plVar2[1];
  if (lVar5 == 0) {
    lVar5 = *plVar2;
  }
  puVar6 = (ushort *)FUN_101608c50(lVar5);
  if (puVar6 == (ushort *)0x0) {
    puVar6 = (ushort *)0x0;
  }
  else {
    puVar6 = (ushort *)((ulonglong)*puVar6 + 2 + (longlong)puVar6);
  }
  if (puVar6 == (ushort *)0x0) {
    return 0xffffffffffffffff;
  }
  uVar9 = (ulonglong)*puVar6;
  uVar4 = uVar9;
  if (param_2 != (char *)0x0) {
    if ((longlong)param_3 < 0) {
      if (under_debugger == '\0') {
        interr(0x4c9);
        pcVar3 = (code *)swi(3);
        uVar4 = (*pcVar3)();
        return uVar4;
      }
      pcVar3 = (code *)swi(3);
      uVar4 = (*pcVar3)();
      return uVar4;
    }
    if (param_3 == 0) {
      return 0;
    }
    uVar4 = param_3 - 1;
    if (uVar9 < param_3) {
      uVar4 = uVar9;
    }
    iVar7 = 0;
    if (0 < (longlong)uVar4) {
      lVar5 = 2 - (longlong)param_2;
      do {
        cVar1 = param_2[(longlong)puVar6 + lVar5];
        iVar7 = iVar7 + 1;
        *param_2 = cVar1;
        param_2 = param_2 + 1;
      } while ((longlong)iVar7 < (longlong)uVar4);
      if (cVar1 == '\0') {
        return uVar4 - 1;
      }
    }
    *param_2 = '\0';
  }
  return uVar4;
}

