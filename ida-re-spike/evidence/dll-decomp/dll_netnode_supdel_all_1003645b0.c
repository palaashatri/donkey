// requested: netnode_supdel_all
// resolved: netnode_supdel_all @ 1003645b0


bool netnode_supdel_all(longlong param_1,undefined1 param_2)

{
  undefined2 *puVar1;
  longlong *plVar2;
  longlong lVar3;
  undefined8 uVar4;
  char cVar5;
  int iVar6;
  char *pcStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x3645b0  1204  netnode_supdel_all */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    return false;
  }
  puVar1 = (undefined2 *)((longlong)plVar2 + 0x35);
  *puVar1 = 10;
  lVar3 = func_0x0001003b3bd0(param_1);
  plVar2[7] = lVar3;
  *(undefined1 *)(plVar2 + 8) = param_2;
  lVar3 = *plVar2;
  if ((*(char *)(lVar3 + 0x1764) == '\0') || (cVar5 = must_journal(), cVar5 == '\0')) {
    iVar6 = FUN_10160b930(lVar3,puVar1,0);
  }
  else {
    uVar4 = get_undo_param(1);
    *(undefined8 *)(lVar3 + 0x38) = uVar4;
    pcStack_28 = (char *)0x0;
    lStack_20 = 0;
    uStack_18 = 0;
    iVar6 = FUN_10160b930(lVar3,puVar1,&pcStack_28);
    if (iVar6 != 0) {
      if ((lStack_20 == 0) || (*pcStack_28 != '\x05')) {
        func_0x00010010e9f0(1);
      }
      else {
        reset_undo();
      }
    }
    if (pcStack_28 != (char *)0x0) {
      lStack_20 = 0;
      func_0x0001003afc60();
    }
  }
  return iVar6 != 0;
}

