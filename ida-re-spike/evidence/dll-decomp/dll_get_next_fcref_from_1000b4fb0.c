// requested: get_next_fcref_from
// resolved: get_next_fcref_from @ 1000b4fb0


longlong get_next_fcref_from(undefined8 param_1,longlong param_2)

{
  longlong lVar1;
  longlong lStack_18;
  undefined1 uStack_10;
  
                    /* 0xb4fb0  707  get_next_fcref_from */
  lVar1 = lRam0000000101fddb40;
  uStack_10 = *(undefined1 *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x730);
  lStack_18 = param_2;
  FUN_1000b2e20(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&lStack_18,param_1);
  if (lStack_18 != -1) {
    *(undefined1 *)(*(longlong *)(lVar1 + 0x668) + 0x730) = uStack_10;
  }
  return lStack_18;
}

