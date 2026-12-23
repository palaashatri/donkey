// requested: gen_flow_graph
// resolved: gen_flow_graph @ 10024b7a0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong gen_flow_graph(undefined8 param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4
                        ,undefined8 param_5,uint param_6)

{
  int iVar1;
  longlong *plVar2;
  ulonglong uVar3;
  uint uVar4;
  
                    /* 0x24b7a0  516  gen_flow_graph */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  FUN_100056c60(&UNK_1019b1720);
  if ((param_6 & 0x6000) == 0) {
    uVar4 = 0x4000;
    if (*(int *)(*(longlong *)(*plVar2 + 0x668) + 0x134) == 1) {
      uVar4 = 0x2000;
    }
    param_6 = param_6 | uVar4;
  }
  uVar4 = (param_6 & 0x1000 | 0x40000) >> 0xc;
  if ((param_6 & 0x2000) == 0) {
    plVar2 = (longlong *)qalloc_or_throw(0x68);
    if (plVar2 == (longlong *)0x0) {
      plVar2 = (longlong *)0x0;
    }
    else {
      FUN_1002146f0(plVar2,param_2,param_3,param_4,param_5,uVar4,plVar2);
      *plVar2 = (longlong)&UNK_1019b1310;
    }
  }
  else {
    plVar2 = (longlong *)qalloc_or_throw(0x68);
    if (plVar2 == (longlong *)0x0) {
      plVar2 = (longlong *)0x0;
    }
    else {
      FUN_1002146f0(plVar2,param_2,param_3,param_4,param_5,uVar4,plVar2);
      *plVar2 = (longlong)&UNK_1019b1518;
    }
  }
  if (((char)plVar2[1] == '\0') && (iVar1 = (**(code **)(*plVar2 + 0x30))(plVar2), iVar1 != 0)) {
    uVar3 = FUN_100247f20(param_1,plVar2,param_6);
  }
  else {
    (*_callui)(0x18,10,0,&callui);
    if ((char)plVar2[1] == '\0') {
      FUN_10004c210(&UNK_1019b1740);
    }
    uVar3 = (**(code **)*plVar2)(plVar2,1);
    uVar3 = uVar3 & 0xffffffffffffff00;
  }
  return uVar3;
}

