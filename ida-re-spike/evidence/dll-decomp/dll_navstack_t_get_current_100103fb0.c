// requested: navstack_t_get_current
// resolved: navstack_t_get_current @ 100103fb0


undefined1 navstack_t_get_current(undefined8 *param_1,undefined8 param_2,undefined8 param_3)

{
  undefined8 uVar1;
  undefined8 uVar2;
  undefined *puVar3;
  undefined1 uVar4;
  int iVar5;
  longlong lVar6;
  undefined *puVar7;
  bool bVar8;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0x103fb0  1141  navstack_t_get_current */
  uVar1 = *param_1;
  uVar2 = **(undefined8 **)(lRam0000000101fddb40 + 0x668);
  puStack_48 = (undefined *)0x0;
  lStack_40 = 0;
  uStack_38 = 0;
  lVar6 = func_0x000100364380(uVar1,&puStack_48,0x48);
  puVar3 = puStack_48;
  do {
    puStack_48 = puVar3;
    if (lVar6 < 1) {
      uVar4 = 0;
code_r0x0001000fad0b:
      if (puStack_48 != (undefined *)0x0) {
        lStack_40 = 0;
        func_0x0001003afc60();
      }
      return uVar4;
    }
    bVar8 = lStack_40 != 0;
    puVar7 = &UNK_10198c24b;
    if (lStack_40 != 0) {
      puVar7 = puVar3;
    }
    iVar5 = func_0x0001015f0e32(puVar7,param_3);
    if (iVar5 == 0) {
      uVar4 = FUN_1000ffda0(uVar2,param_2,uVar1,param_3,0);
      goto code_r0x0001000fad0b;
    }
    puVar7 = &UNK_10198c24b;
    if (bVar8) {
      puVar7 = puVar3;
    }
    lVar6 = netnode_qhashnext(uVar1,&puStack_48,puVar7,0x48);
    puVar3 = puStack_48;
  } while( true );
}

