// requested: vcred_do_load_proxy_password
// resolved: vcred_do_load_proxy_password @ 100374670


bool vcred_do_load_proxy_password(longlong param_1,longlong param_2,undefined8 param_3)

{
  char cVar1;
  longlong *plVar2;
  undefined *puVar3;
  undefined *puVar4;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  
  lStack_30 = 0;
  uStack_28 = 0;
  uStack_20 = 0;
  plVar2 = (longlong *)FUN_1003752d0();
  puStack_48 = (undefined *)0x0;
  lStack_40 = 0;
  uStack_38 = 0;
  FUN_100372ea0(param_1 + 8,&puStack_48,0);
  puVar3 = &UNK_10198c24b;
                    /* 0x374670  1862  vcred_do_load_proxy_password */
  puVar4 = &UNK_10198c24b;
  if (lStack_40 != 0) {
    puVar4 = puStack_48;
  }
  if (*(longlong *)(param_1 + 0x30) != 0) {
    puVar3 = *(undefined **)(param_1 + 0x28);
  }
  cVar1 = (**(code **)(*plVar2 + 8))(plVar2,&lStack_30,puVar3,puVar4,&UNK_1019c21f0,param_3);
  if (cVar1 != '\0') {
    *(undefined8 *)(param_2 + 8) = 0;
    FUN_10002b430(param_2,lStack_30,uStack_28);
  }
  if (puStack_48 != (undefined *)0x0) {
    func_0x0001003afc60(puStack_48);
  }
  if (lStack_30 != 0) {
    uStack_28 = 0;
    func_0x0001003afc60();
  }
  return cVar1 != '\0';
}

