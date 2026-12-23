// requested: register_custom_fixup
// resolved: register_custom_fixup @ 10009e1b0


ulonglong register_custom_fixup(undefined8 param_1)

{
  ulonglong uVar1;
  ulonglong uVar2;
  
                    /* 0x9e1b0  1545  register_custom_fixup */
  uVar1 = FUN_10009cc80(*(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620) + 0x10,
                        param_1,0);
  uVar2 = uVar1 | 0x8000;
  if ((int)uVar1 == -1) {
    uVar2 = uVar1 & 0xffffffffffff0000;
  }
  return uVar2;
}

