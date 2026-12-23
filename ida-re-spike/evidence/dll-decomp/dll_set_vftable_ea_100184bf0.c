// requested: set_vftable_ea
// resolved: set_vftable_ea @ 100184bf0


undefined8 set_vftable_ea(undefined4 param_1,ulonglong param_2)

{
  char cVar1;
  longlong *plVar2;
  undefined8 *puVar3;
  longlong *plVar4;
  longlong *plVar5;
  bool bVar6;
  undefined4 auStackX_10 [2];
  ulonglong auStackX_18 [2];
  
                    /* 0x184bf0  1701  set_vftable_ea */
  puVar3 = *(undefined8 **)(lRam0000000101fddb40 + 0x720);
  bVar6 = param_2 == 0xffffffffffffffff;
  auStackX_10[0] = param_1;
  auStackX_18[0] = param_2;
  if (bVar6) {
    auStackX_18[0] = func_0x000100363820(puVar3 + 1,*puVar3,param_1,0x41);
  }
  plVar2 = (longlong *)puVar3[2];
  plVar4 = (longlong *)plVar2[1];
  cVar1 = *(char *)((longlong)plVar4 + 0x19);
  plVar5 = plVar2;
  while (cVar1 == '\0') {
    if ((ulonglong)plVar4[4] < auStackX_18[0]) {
      plVar4 = plVar4 + 2;
    }
    else {
      plVar5 = plVar4;
    }
    plVar4 = (longlong *)*plVar4;
    cVar1 = *(char *)((longlong)plVar4 + 0x19);
  }
  if (((*(char *)((longlong)plVar5 + 0x19) == '\0') && ((ulonglong)plVar5[4] <= auStackX_18[0])) &&
     (plVar5 != plVar2)) {
    if (bVar6) {
      FUN_100061bb0(auStackX_18,puVar3 + 2,plVar5,0x98);
      func_0x000100363930(puVar3 + 1,*puVar3,param_1,0x41);
      return 1;
    }
  }
  else if (!bVar6) {
    FUN_100062490(puVar3 + 2,auStackX_18,auStackX_10,0x97);
    func_0x0001003639d0(puVar3 + 1,*puVar3,auStackX_10[0],auStackX_18,8,0x41);
    return 1;
  }
  return 0;
}

