// requested: get_file_type_name
// resolved: get_file_type_name @ 10025e120


longlong get_file_type_name(longlong param_1,undefined8 param_2)

{
  ulonglong uVar1;
  undefined4 uVar2;
  longlong lVar3;
  longlong lVar4;
  undefined *puVar5;
  undefined *puStack_38;
  ulonglong uStack_30;
  ulonglong uStack_28;
  
                    /* 0x25e120  604  get_file_type_name */
  puStack_38 = (undefined *)0x0;
  uStack_30 = 0;
  uStack_28 = 0;
  lVar3 = FUN_1001da240(uRam0000000101fddb40,&puStack_38,0x45);
  if (lVar3 < 1) {
    uVar2 = getinf(5);
    lVar3 = func_0x0001003bf660(&UNK_1019b2470,0x1a,uVar2);
    if ((lVar3 == 0) || (lVar4 = func_0x0001015f0e20(lVar3), lVar4 == 0)) {
      uStack_30 = 0;
      puVar5 = &UNK_10198c24b;
      goto code_r0x00010025e211;
    }
    uVar1 = lVar4 + 1;
    if (uStack_28 < uVar1) {
      puStack_38 = (undefined *)qvector_reserve(&puStack_38,puStack_38,uVar1,1);
    }
    uStack_30 = uVar1;
    func_0x0001015f0dc6(puStack_38,lVar3,lVar4);
    puStack_38[lVar4] = 0;
  }
  if (uStack_30 == 0) {
    puVar5 = &UNK_10198c24b;
  }
  else {
    puVar5 = puStack_38;
  }
code_r0x00010025e211:
  lVar3 = qstpncpy(param_1,puVar5,param_2);
  if (puStack_38 != (undefined *)0x0) {
    uStack_30 = 0;
    func_0x0001003afc60();
  }
  return lVar3 - param_1;
}

