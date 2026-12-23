// requested: get_next_fcref_to
// resolved: get_next_fcref_to @ 1000b5020


longlong get_next_fcref_to(undefined8 param_1,longlong param_2)

{
  longlong lVar1;
  longlong lStack_18;
  undefined1 uStack_10;
  
                    /* 0xb5020  708  get_next_fcref_to */
  lVar1 = lRam0000000101fddb40;
  uStack_10 = *(undefined1 *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x730);
  lStack_18 = param_2;
  FUN_1000b2ef0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&lStack_18,param_1);
  if (lStack_18 != -1) {
    *(undefined1 *)(*(longlong *)(lVar1 + 0x668) + 0x730) = uStack_10;
  }
  return lStack_18;
}

