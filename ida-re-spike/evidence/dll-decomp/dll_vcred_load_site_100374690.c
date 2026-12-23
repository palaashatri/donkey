// requested: vcred_load_site
// resolved: vcred_load_site @ 100374690


ulonglong vcred_load_site(longlong param_1)

{
  ulonglong uVar1;
  undefined *puVar2;
  undefined *puStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x374690  1864  vcred_load_site */
  puStack_28 = (undefined *)0x0;
  lStack_20 = 0;
  uStack_18 = 0;
  FUN_100373610(param_1,&puStack_28);
  puVar2 = &UNK_10198c24b;
  if (lStack_20 != 0) {
    puVar2 = puStack_28;
  }
  uVar1 = reg_str_get(param_1 + 0xb0,&UNK_1019c23a0,puVar2);
  if (puStack_28 == (undefined *)0x0) {
    return uVar1;
  }
  func_0x0001003afc60(puStack_28);
  return uVar1 & 0xff;
}

