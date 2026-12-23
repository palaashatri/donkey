// requested: get_debugger_plugins
// resolved: get_debugger_plugins @ 10011b040


longlong get_debugger_plugins(longlong *param_1)

{
  char cVar1;
  char *pcVar2;
  longlong lVar3;
  longlong lVar4;
  longlong *plVar5;
  undefined1 uStackX_8;
  
                    /* 0x11b040  568  get_debugger_plugins */
  cVar1 = func_0x00010009ef90();
  lVar4 = 0;
  if (cVar1 == '\0') {
    lVar3 = 0;
  }
  else {
    lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x6b0);
    if (lVar3 != 0) {
      pcVar2 = (char *)(lVar3 + 0x28);
      plVar5 = (longlong *)(lVar3 + 0x10);
      goto code_r0x00010011b091;
    }
  }
  pcVar2 = (char *)0x101fddc58;
  plVar5 = (longlong *)0x101fddc68;
code_r0x00010011b091:
  if (*pcVar2 == '\0') {
    *pcVar2 = '\x01';
    FUN_1001164f0(lVar3,0,1);
    FUN_100113c40(*plVar5,plVar5[1] * 0x10 + *plVar5,plVar5[1] * 0x10 >> 4,uStackX_8);
  }
  if (param_1 != (longlong *)0x0) {
    if (plVar5[1] != 0) {
      lVar4 = *plVar5;
    }
    *param_1 = lVar4;
  }
  return plVar5[1];
}

