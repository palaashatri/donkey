// requested: is_auto_enabled
// resolved: is_auto_enabled @ 1000f1c90


ulonglong is_auto_enabled(void)

{
  ulonglong uVar1;
  
                    /* 0xf1c90  977  is_auto_enabled */
  uVar1 = func_0x00010009ef90();
  if (((char)uVar1 == '\0') ||
     (uVar1 = **(ulonglong **)(lRam0000000101fddb40 + 0x668),
     *(char *)(*(longlong *)(uVar1 + 0x5e0) + 0x5d) == '\0')) {
    return uVar1 & 0xffffffffffffff00;
  }
  return CONCAT71((int7)(uVar1 >> 8),1);
}

