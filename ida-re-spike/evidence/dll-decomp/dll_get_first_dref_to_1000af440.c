// requested: get_first_dref_to
// resolved: get_first_dref_to @ 1000af440


void get_first_dref_to(undefined8 param_1)

{
  longlong lVar1;
  longlong lStack_18;
  undefined1 uStack_10;
  
                    /* 0xaf440  611  get_first_dref_to */
  lVar1 = lRam0000000101fddb40;
  lStack_18 = -1;
  uStack_10 = 0;
  FUN_1000ad020(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&lStack_18,param_1);
  if (lStack_18 != -1) {
    *(undefined1 *)(*(longlong *)(lVar1 + 0x668) + 0x730) = uStack_10;
  }
  return;
}

