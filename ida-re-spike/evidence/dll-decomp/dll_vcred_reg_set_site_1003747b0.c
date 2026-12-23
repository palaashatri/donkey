// requested: vcred_reg_set_site
// resolved: vcred_reg_set_site @ 1003747b0


void vcred_reg_set_site(longlong param_1,longlong param_2)

{
  undefined *puVar1;
  undefined *puVar2;
  undefined *puStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x3747b0  1867  vcred_reg_set_site */
  if ((1 < *(ulonglong *)(param_1 + 0x30)) && (1 < *(ulonglong *)(param_1 + 0x10))) {
    puStack_28 = (undefined *)0x0;
    lStack_20 = 0;
    uStack_18 = 0;
    FUN_100373610(param_1,&puStack_28);
    puVar1 = puStack_28;
    if (param_2 == 0) {
      puVar2 = &UNK_10198c24b;
      if (lStack_20 != 0) {
        puVar2 = puStack_28;
      }
      reg_delete(&UNK_1019c23a0,puVar2);
    }
    else {
      puVar2 = &UNK_10198c24b;
      if (lStack_20 != 0) {
        puVar2 = puStack_28;
      }
      reg_str_set(&UNK_1019c23a0,puVar2,param_2);
    }
    if (puVar1 != (undefined *)0x0) {
      qfree(puVar1);
    }
  }
  return;
}

