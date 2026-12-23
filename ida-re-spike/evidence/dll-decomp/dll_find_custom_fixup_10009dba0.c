// requested: find_custom_fixup
// resolved: find_custom_fixup @ 10009dba0


ulonglong find_custom_fixup(undefined8 param_1)

{
  ulonglong uVar1;
  ulonglong uVar2;
  
                    /* 0x9dba0  440  find_custom_fixup */
  uVar1 = FUN_10009aee0(*(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620) + 0x10,
                        param_1);
  uVar2 = uVar1 | 0x8000;
  if ((int)uVar1 == -1) {
    uVar2 = uVar1 & 0xffffffffffff0000;
  }
  return uVar2;
}

