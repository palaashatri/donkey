// requested: make_name_weak
// resolved: make_name_weak @ 1000982d0


void make_name_weak(undefined8 param_1)

{
  undefined8 *puVar1;
  char cVar2;
  undefined8 uVar3;
  longlong lVar4;
  ulonglong uVar5;
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined1 auStack_18 [16];
  
                    /* 0x982d0  1115  make_name_weak */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar5 = FUN_10006d8f0(puVar1,param_1,4);
  if ((uVar5 & 0xc000) != 0) {
    func_0x00010007e680(param_1,8);
    cVar2 = FUN_1000956b0(puVar1,param_1);
    if (cVar2 != '\0') {
      uVar3 = ea2node(param_1);
      lVar4 = netnode_get_name(uVar3,0);
      if (0 < lVar4) {
        FUN_10014cc30(*puVar1,param_1);
        FUN_100111790(2,1,param_1);
        uStack_28 = 1;
        uStack_20 = 0;
        FUN_1003aea00(auStack_18,&uStack_28,2);
        func_0x000100285900(&uStack_28,1);
      }
      return;
    }
    FUN_100090900();
  }
  return;
}

