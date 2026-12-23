// requested: vault_errstr
// resolved: vault_errstr @ 10194ed90


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void vault_errstr(longlong *param_1,uint param_2,undefined *param_3)

{
  undefined1 *puVar1;
  longlong lVar2;
  undefined *puVar3;
  undefined1 *puStack_28;
  longlong lStack_20;
  longlong lStack_18;
  
                    /* 0x194ed90  1855  vault_errstr */
  puStack_28 = (undefined1 *)0x0;
  lStack_20 = 0;
  lStack_18 = 0;
  if (param_2 < 0x3a) {
    if (param_3 == (undefined *)0x0) {
      puVar3 = (undefined *)get_error_string(0);
      param_3 = &UNK_10198f3cf;
      if (puVar3 != (undefined *)0x0) {
        param_3 = puVar3;
      }
    }
    FUN_10002cc20(&puStack_28,*(undefined8 *)(&UNK_101e29640 + (ulonglong)param_2 * 8),param_3);
  }
  else {
    puStack_28 = (undefined1 *)qvector_reserve(&puStack_28,0,2,1);
    lStack_20 = 2;
    *puStack_28 = (char)_UNK_10198c268;
    puStack_28[1] = 0;
  }
  puVar1 = (undefined1 *)*param_1;
  lVar2 = param_1[2];
  *param_1 = (longlong)puStack_28;
  param_1[1] = lStack_20;
  param_1[2] = lStack_18;
  if (puVar1 != (undefined1 *)0x0) {
    lStack_20 = 0;
    puStack_28 = puVar1;
    lStack_18 = lVar2;
    func_0x0001003afc60();
  }
  return;
}

