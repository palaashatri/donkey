// requested: vcred_do_load_password
// resolved: vcred_do_load_password @ 100374600


bool vcred_do_load_password(longlong param_1,longlong param_2,undefined8 param_3)

{
  char cVar1;
  longlong *plVar2;
  undefined *puVar3;
  undefined *puVar4;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  undefined *puStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  
                    /* 0x374600  1861  vcred_do_load_password */
  puStack_30 = &UNK_100374624;
  cVar1 = FUN_100373780();
  if (cVar1 != '\0') {
    return true;
  }
  puStack_30 = &UNK_10037462d;
  FUN_100373880();
  puStack_30 = (undefined *)0x0;
  uStack_28 = 0;
  uStack_20 = 0;
  plVar2 = (longlong *)FUN_1003752d0();
  puStack_48 = (undefined *)0x0;
  lStack_40 = 0;
  uStack_38 = 0;
  FUN_100372ea0(param_1 + 8,&puStack_48,0);
  puVar3 = &UNK_10198c24b;
  puVar4 = &UNK_10198c24b;
  if (lStack_40 != 0) {
    puVar4 = puStack_48;
  }
  if (*(longlong *)(param_1 + 0x30) != 0) {
    puVar3 = *(undefined **)(param_1 + 0x28);
  }
  cVar1 = (**(code **)(*plVar2 + 8))(plVar2,&puStack_30,puVar3,puVar4,&UNK_1019c2140,param_3);
  if (cVar1 != '\0') {
    *(undefined8 *)(param_2 + 8) = 0;
    FUN_10002b430(param_2,puStack_30,uStack_28);
  }
  if (puStack_48 != (undefined *)0x0) {
    func_0x0001003afc60(puStack_48);
  }
  if (puStack_30 != (undefined *)0x0) {
    uStack_28 = 0;
    func_0x0001003afc60();
  }
  return cVar1 != '\0';
}

