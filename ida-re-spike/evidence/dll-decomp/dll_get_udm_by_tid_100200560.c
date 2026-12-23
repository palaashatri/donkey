// requested: get_udm_by_tid
// resolved: get_udm_by_tid @ 100200560


undefined8 get_udm_by_tid(undefined8 *param_1,undefined8 param_2,undefined8 param_3)

{
  undefined8 uVar1;
  char cVar2;
  uint uVar3;
  undefined *puVar4;
  undefined8 uVar5;
  undefined *puVar6;
  undefined8 uStackX_20;
  undefined *puStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  
                    /* 0x200560  828  get_udm_by_tid */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  puVar4 = (undefined *)0x0;
  uStackX_20 = 0;
  uVar5 = 0xffffffffffffffff;
  puStack_38 = (undefined *)0x0;
  lStack_30 = 0;
  uStack_28 = 0;
  cVar2 = FUN_1001f8e10(uVar1,&uStackX_20);
  if (cVar2 != '\0') {
    uVar3 = get_tinfo_property(uStackX_20,2);
    if (((uVar3 & 0x3f) == 0xd) || ((uVar3 & 0x3f) == 0x1d)) {
      cVar2 = FUN_1001ff690(uVar1,&puStack_38,param_3);
      puVar4 = puStack_38;
      if (cVar2 != '\0') {
        puVar6 = &UNK_10198c24b;
        if (lStack_30 != 0) {
          puVar6 = puStack_38;
        }
        uVar5 = FUN_1001f8ed0(uVar1,param_2,puVar6,&uStackX_20);
        if (param_1 != (undefined8 *)0x0) {
          uVar1 = *param_1;
          *param_1 = uStackX_20;
          uStackX_20 = uVar1;
        }
      }
    }
  }
  if (puVar4 != (undefined *)0x0) {
    func_0x0001003afc60(puVar4);
  }
  clear_tinfo_t(&uStackX_20);
  return uVar5;
}

