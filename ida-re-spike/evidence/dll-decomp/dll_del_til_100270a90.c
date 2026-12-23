// requested: del_til
// resolved: del_til @ 100270a90


char del_til(longlong param_1)

{
  longlong lVar1;
  undefined8 *puVar2;
  char cVar3;
  longlong lVar4;
  undefined *puVar5;
  undefined *puStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x270a90  308  del_til */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  puStack_28 = (undefined *)0x0;
  lStack_20 = 0;
  uStack_18 = 0;
  if (param_1 != 0) {
    lVar4 = func_0x0001015f0e20();
    lVar1 = lVar4 + 1;
    puVar5 = (undefined *)0x0;
    if (lVar1 != 0) {
      puVar5 = (undefined *)qvector_reserve(&puStack_28,0,lVar1,1);
      puStack_28 = puVar5;
    }
    lStack_20 = lVar1;
    func_0x0001015f0dc6(puVar5,param_1,lVar4);
    puStack_28[lVar4] = 0;
  }
  cVar3 = FUN_1002619e0(*puVar2,param_1,1);
  if (cVar3 != '\0') {
    puVar5 = &UNK_10198c24b;
    if (lStack_20 != 0) {
      puVar5 = puStack_28;
    }
    FUN_10026c6d0(0x95,puVar5);
  }
  if (puStack_28 != (undefined *)0x0) {
    lStack_20 = 0;
    func_0x0001003afc60();
  }
  return cVar3;
}

