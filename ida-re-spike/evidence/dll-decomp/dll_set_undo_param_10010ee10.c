// requested: set_undo_param
// resolved: set_undo_param @ 10010ee10


undefined8 set_undo_param(int param_1,longlong param_2)

{
  longlong lVar1;
  code *pcVar2;
  char cVar3;
  undefined8 uVar4;
  bool bVar5;
  
                    /* 0x10ee10  1700  set_undo_param */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x718);
  if (param_1 == 1) {
    *(longlong *)(lVar1 + 0x60) = param_2;
    bVar5 = param_2 == 0;
  }
  else {
    if (param_1 == 2) {
      *(longlong *)(lVar1 + 0x58) = param_2;
      if (param_2 != 0) {
        FUN_10010d370(lVar1,0);
        return 1;
      }
      goto code_r0x00010010ee6e;
    }
    if (param_1 != 3) {
      if (under_debugger == '\0') {
        interr(0x6db);
        pcVar2 = (code *)swi(3);
        uVar4 = (*pcVar2)();
        return uVar4;
      }
      pcVar2 = (code *)swi(3);
      uVar4 = (*pcVar2)();
      return uVar4;
    }
    *(bool *)(lVar1 + 0x70) = param_2 != 0;
    if (param_2 != 0) {
      return 1;
    }
    cVar3 = func_0x0001000eeca0();
    bVar5 = cVar3 == '\0';
  }
  if (!bVar5) {
    return 1;
  }
code_r0x00010010ee6e:
  FUN_10010d570(lVar1 + 8);
  *(undefined8 *)(lVar1 + 0x20) = *(undefined8 *)(lVar1 + 8);
  *(undefined8 *)(lVar1 + 0x68) = 0;
  *(undefined1 *)(lVar1 + 0x78) = 0;
  return 1;
}

