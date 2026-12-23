// requested: netnode_delblob
// resolved: netnode_delblob @ 100363fd0


ulonglong netnode_delblob(longlong param_1,longlong param_2,uint param_3)

{
  ushort uVar1;
  longlong *plVar2;
  code *pcVar3;
  char cVar4;
  longlong lVar5;
  undefined8 uVar6;
  ulonglong uVar7;
  longlong lVar8;
  uint uVar9;
  longlong alStack_48 [4];
  
                    /* 0x363fd0  1168  netnode_delblob */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    return 0;
  }
  uVar9 = 0;
  do {
    lVar8 = param_2 + 1;
    if (((param_3 & 0x100) != 0) && (pcRam0000000101fe5b28 != (code *)0x0)) {
      param_2 = (*pcRam0000000101fe5b28)(param_2);
    }
    *(undefined2 *)((longlong)plVar2 + 0x35) = 10;
    lVar5 = func_0x0001003b3bd0(param_1);
    plVar2[7] = lVar5;
    *(char *)(plVar2 + 8) = (char)param_3;
    uVar1 = *(ushort *)((longlong)plVar2 + 0x35);
    if ((param_3 & 0x800) == 0) {
      if ((uint)(ushort)(uVar1 + 8) != uVar1 + 8) goto code_r0x00010036ebae;
      *(ushort *)((longlong)plVar2 + 0x35) = uVar1 + 8;
      uVar6 = func_0x0001003b3bd0(param_2);
      *(undefined8 *)((longlong)plVar2 + 0x41) = uVar6;
    }
    else {
      if ((uint)(ushort)(uVar1 + 1) != uVar1 + 1) {
code_r0x00010036ebae:
        abort();
        pcVar3 = (code *)swi(3);
        uVar7 = (*pcVar3)();
        return uVar7;
      }
      *(ushort *)((longlong)plVar2 + 0x35) = uVar1 + 1;
      *(char *)((longlong)plVar2 + 0x41) = (char)param_2;
    }
    lVar5 = *plVar2;
    if ((*(char *)(lVar5 + 0x1764) == '\0') || (cVar4 = must_journal(), cVar4 == '\0')) {
      cVar4 = FUN_101609c30(lVar5,(longlong)plVar2 + 0x35,0);
    }
    else {
      alStack_48[0] = 0;
      alStack_48[1] = 0;
      alStack_48[2] = 0;
      cVar4 = FUN_101609c30(lVar5,(longlong)plVar2 + 0x35,alStack_48);
      if (cVar4 != '\0') {
        func_0x00010010e9f0(1,alStack_48[0]);
      }
      if (alStack_48[0] != 0) {
        alStack_48[1] = 0;
        func_0x0001003afc60();
      }
    }
    if (cVar4 == '\0') {
      return (ulonglong)uVar9;
    }
    uVar9 = uVar9 + 1;
    param_2 = lVar8;
  } while( true );
}

