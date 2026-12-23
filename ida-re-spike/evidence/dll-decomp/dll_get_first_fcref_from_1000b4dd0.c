// requested: get_first_fcref_from
// resolved: get_first_fcref_from @ 1000b4dd0


longlong get_first_fcref_from(undefined8 param_1)

{
  longlong lVar1;
  longlong lStack_18;
  undefined1 uStack_10;
  
                    /* 0xb4dd0  612  get_first_fcref_from */
  lVar1 = lRam0000000101fddb40;
  lStack_18 = -1;
  uStack_10 = 0;
  FUN_1000b2b40(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&lStack_18,param_1);
  if (lStack_18 != -1) {
    *(undefined1 *)(*(longlong *)(lVar1 + 0x668) + 0x730) = uStack_10;
  }
  return lStack_18;
}

