// requested: netnode_qhashfirst
// resolved: netnode_qhashfirst @ 100364380


undefined8 netnode_qhashfirst(longlong param_1,longlong *param_2,undefined4 param_3)

{
  longlong *plVar1;
  uint uVar2;
  longlong lVar3;
  longlong lVar4;
  undefined8 uVar5;
  
                    /* 0x364380  1191  netnode_qhashfirst */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    uVar5 = 0xffffffffffffffff;
  }
  else {
    if (plVar1[1] == 0) {
      *(undefined2 *)((longlong)plVar1 + 0x35) = 10;
      lVar3 = func_0x0001003b3bd0(param_1);
      plVar1[7] = lVar3;
      *(char *)(plVar1 + 8) = (char)param_3;
    }
    else {
      *(undefined2 *)((longlong)plVar1 + 0x35) = 6;
      uVar2 = (uint)param_1;
      *(uint *)(plVar1 + 7) =
           uVar2 >> 0x18 | (uVar2 & 0xff0000) >> 8 | (uVar2 & 0xff00) << 8 | uVar2 << 0x18;
      *(char *)((longlong)plVar1 + 0x3c) = (char)param_3;
    }
    lVar3 = plVar1[1];
    if (lVar3 == 0) {
      lVar3 = *plVar1;
    }
    lVar4 = FUN_101608c50(lVar3,(longlong)plVar1 + 0x35);
    lVar3 = 0;
    if (lVar4 != 0) {
      lVar3 = lVar4 + -1;
    }
    if (lVar3 == 0) {
      uVar5 = FUN_100370950(plVar1,param_3,param_1,param_2,0,0,1);
    }
    else {
      if ((param_2 != (longlong *)0x0) && (*param_2 != 0)) {
        param_2[1] = 0;
        func_0x0001003afc60();
        *param_2 = 0;
        param_2[2] = 0;
      }
      uVar5 = 0;
    }
  }
  return uVar5;
}

