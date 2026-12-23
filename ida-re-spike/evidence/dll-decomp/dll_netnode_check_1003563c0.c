// requested: netnode_check
// resolved: netnode_check @ 1003563c0


undefined8
netnode_check(undefined4 *param_1,undefined8 param_2,undefined8 param_3,undefined1 param_4)

{
  longlong *plVar1;
  longlong lVar2;
  longlong lVar3;
  char cVar4;
  
                    /* 0x3563c0  1164  netnode_check */
  lVar3 = lRam0000000101fc2c48;
  plVar1 = *(longlong **)(lRam0000000101fc2c48 + 0x5e8);
  *param_1 = 0xffffffff;
  lVar2 = *plVar1;
  if (lVar2 != 0) {
    cVar4 = FUN_10035c430(lVar2,lVar3,param_1,param_2,param_3,param_4,plVar1[0x109]);
    if (cVar4 != '\0') {
      return 1;
    }
  }
  return 0;
}

