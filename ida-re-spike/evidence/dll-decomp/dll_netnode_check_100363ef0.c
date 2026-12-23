// requested: netnode_check
// resolved: netnode_check @ 100363ef0


undefined8
netnode_check(undefined8 *param_1,undefined8 param_2,undefined8 param_3,undefined1 param_4)

{
  longlong *plVar1;
  longlong lVar2;
  longlong lVar3;
  char cVar4;
  
                    /* 0x363ef0  1165  netnode_check */
  lVar3 = lRam0000000101fddb40;
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  *param_1 = 0xffffffffffffffff;
  lVar2 = *plVar1;
  if (lVar2 != 0) {
    cVar4 = FUN_10036b670(lVar2,lVar3,param_1,param_2,param_3,param_4,plVar1[0x10a]);
    if (cVar4 != '\0') {
      return 1;
    }
  }
  return 0;
}

