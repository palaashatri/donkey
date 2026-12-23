// requested: del_fixup
// resolved: del_fixup @ 10009db80


void del_fixup(ulonglong param_1)

{
  char cVar1;
  longlong *plVar2;
  undefined8 *puVar3;
  longlong *plVar4;
  longlong *plVar5;
  undefined1 auStackX_8 [8];
  
                    /* 0x9db80  282  del_fixup */
  puVar3 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  plVar2 = (longlong *)puVar3[0xfa];
  plVar4 = (longlong *)plVar2[1];
  cVar1 = *(char *)((longlong)plVar4 + 0x19);
  plVar5 = plVar2;
  while (cVar1 == '\0') {
    if ((ulonglong)plVar4[4] < param_1) {
      plVar4 = plVar4 + 2;
    }
    else {
      plVar5 = plVar4;
    }
    plVar4 = (longlong *)*plVar4;
    cVar1 = *(char *)((longlong)plVar4 + 0x19);
  }
  if (((*(char *)((longlong)plVar5 + 0x19) == '\0') && ((ulonglong)plVar5[4] <= param_1)) &&
     (plVar5 != plVar2)) {
    FUN_100098da0(auStackX_8,puVar3 + 0xfa,plVar5,0xa6);
    func_0x000100363930(puVar3 + 0xf9,*puVar3,param_1,0x153);
  }
  return;
}

