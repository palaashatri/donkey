// requested: make_name_non_public
// resolved: make_name_non_public @ 100098170


void make_name_non_public(undefined8 param_1)

{
  undefined8 *puVar1;
  char cVar2;
  undefined8 uVar3;
  longlong lVar4;
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined1 auStack_18 [16];
  
                    /* 0x98170  1111  make_name_non_public */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  clr_abits(param_1,4);
  cVar2 = FUN_1000956b0(puVar1,param_1);
  if (cVar2 == '\0') {
    func_0x00010014ccd0(*puVar1);
    FUN_100111790(2,0,param_1);
    uStack_28 = 1;
    uStack_20 = 0;
    FUN_1003aea00(auStack_18,&uStack_28,2);
    func_0x000100285900(&uStack_28,1);
    return;
  }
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

