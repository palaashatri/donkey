// requested: gen_simple_call_chart
// resolved: gen_simple_call_chart @ 10024b9c0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8
gen_simple_call_chart(undefined8 param_1,undefined8 param_2,undefined8 param_3,uint param_4)

{
  longlong *plVar1;
  uint3 uVar2;
  uint uVar3;
  int iVar4;
  longlong *plVar5;
  undefined8 uVar6;
  
                    /* 0x24b9c0  519  gen_simple_call_chart */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if ((param_4 & 0x6000) == 0) {
    uVar3 = 0x4000;
    if (*(int *)(*(longlong *)(*plVar1 + 0x668) + 0x134) == 1) {
      uVar3 = 0x2000;
    }
    param_4 = param_4 | uVar3;
  }
  FUN_100056c60(&UNK_10198f5c4);
  plVar5 = (longlong *)qalloc_or_throw(0x50);
  uVar2 = (uint3)(param_4 >> 8);
  if ((param_4 & 0x2000) == 0) {
    if (plVar5 == (longlong *)0x0) {
      plVar5 = (longlong *)0x0;
    }
    else {
      plVar5 = (longlong *)
               FUN_100245330(plVar5,*plVar1,param_3,
                             CONCAT31(uVar2 >> 10,(char)(param_4 >> 10)) & 0xffffff01,plVar5);
    }
  }
  else if (plVar5 == (longlong *)0x0) {
    plVar5 = (longlong *)0x0;
  }
  else {
    FUN_100245330(plVar5,*plVar1,param_3,CONCAT31(uVar2 >> 10,(char)(param_4 >> 10)) & 0xffffff01,
                  plVar5);
    *plVar5 = (longlong)&UNK_1019b1828;
  }
  if (((char)plVar5[1] == '\0') && (iVar4 = (**(code **)(*plVar5 + 0x30))(plVar5), iVar4 != 0)) {
    FUN_100247f20(param_1,plVar5,param_4);
    uVar6 = 1;
  }
  else {
    (*_callui)(0x18,10,0,&callui);
    if ((char)plVar5[1] == '\0') {
      FUN_10004c210(&UNK_1019b1ba0);
    }
    (**(code **)*plVar5)(plVar5,1);
    uVar6 = 0;
  }
  return uVar6;
}

