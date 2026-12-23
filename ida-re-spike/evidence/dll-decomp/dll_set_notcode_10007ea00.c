// requested: set_notcode
// resolved: set_notcode @ 10007ea00


void set_notcode(ulonglong param_1)

{
  char cVar1;
  longlong lVar2;
  longlong *plVar3;
  longlong *plVar4;
  uint uVar5;
  longlong *plVar6;
  undefined1 auStack_48 [56];
  undefined8 uStack_10;
  
                    /* 0x7ea00  1661  set_notcode */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  plVar3 = *(longlong **)(lVar2 + 0x4e8);
  plVar4 = (longlong *)plVar3[1];
  cVar1 = *(char *)((longlong)plVar4 + 0x19);
  plVar6 = plVar3;
  while (cVar1 == '\0') {
    if ((ulonglong)plVar4[4] < param_1) {
      plVar4 = plVar4 + 2;
    }
    else {
      plVar6 = plVar4;
    }
    plVar4 = (longlong *)*plVar4;
    cVar1 = *(char *)((longlong)plVar4 + 0x19);
  }
  if (((*(char *)((longlong)plVar6 + 0x19) == '\0') && ((ulonglong)plVar6[4] <= param_1)) &&
     (plVar6 != plVar3)) {
    uVar5 = *(uint *)(plVar6 + 5) | 0x10000000;
    if (uVar5 == *(uint *)(plVar6 + 5)) goto code_r0x00010007ea75;
  }
  else {
    uVar5 = 0x10000000;
  }
  set_aflags(param_1,uVar5);
code_r0x00010007ea75:
  uVar5 = FUN_10006d8f0(lVar2,param_1,4);
  if ((uVar5 & 0x600) == 0x600) {
    uStack_10 = 0;
    FUN_100069bf0(lVar2,param_1,0,1,auStack_48);
  }
  return;
}

