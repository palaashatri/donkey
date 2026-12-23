// requested: add_til
// resolved: add_til @ 1002705e0


int add_til(longlong param_1,undefined4 param_2)

{
  longlong *plVar1;
  int iVar2;
  undefined4 uVar3;
  undefined *puVar4;
  undefined *puStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  undefined8 uStack_10;
  
                    /* 0x2705e0  31  add_til */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  puStack_38 = (undefined *)0x0;
  lStack_30 = 0;
  uStack_28 = 0;
  if (param_1 == 0) {
    FUN_10004c210(&UNK_1019b2df0);
  }
  else {
    lStack_20 = 0;
    uStack_18 = 0;
    uStack_10 = 0;
    iVar2 = add_base_tils(&puStack_38,*(undefined8 *)(*(longlong *)(*plVar1 + 0x668) + 8),0,param_1,
                          1);
    if (lStack_20 != 0) {
      uStack_18 = 0;
      func_0x0001003afc60();
    }
    if (iVar2 != 0) {
      if (iVar2 == 1) {
        iVar2 = FUN_1002651a0(*plVar1,param_1,param_2);
        puVar4 = &UNK_1019b2e10;
        if (iVar2 != 3) {
          puVar4 = &UNK_1019b2e40;
        }
        FUN_10004bc80(puVar4,param_1);
        uVar3 = FUN_10026f5a0();
        FUN_10004bc80(&UNK_1019b2e70,uVar3);
        if (pcRam0000000101fddab8 != (code *)0x0) {
          (*pcRam0000000101fddab8)(0,0xffffffffffffffff);
        }
        if ((iVar2 != 0) && (iVar2 != 3)) {
          FUN_10026c6d0(0x94,param_1);
        }
        goto code_r0x00010027073f;
      }
      if (iVar2 == 2) {
        iVar2 = 1;
        if (pcRam0000000101fddab8 != (code *)0x0) {
          (*pcRam0000000101fddab8)(0,0xffffffffffffffff);
        }
        goto code_r0x00010027073f;
      }
    }
    puVar4 = &UNK_10198c24b;
    if (lStack_30 != 0) {
      puVar4 = puStack_38;
    }
    FUN_10004c210(&UNK_10198f5c4,puVar4);
  }
  iVar2 = 0;
code_r0x00010027073f:
  if (puStack_38 != (undefined *)0x0) {
    lStack_30 = 0;
    func_0x0001003afc60();
  }
  return iVar2;
}

