// requested: is_refresh_requested
// resolved: is_refresh_requested @ 100285770


undefined8 is_refresh_requested(ulonglong param_1)

{
  ulonglong uVar1;
  char cVar2;
  
                    /* 0x285770  1022  is_refresh_requested */
  cVar2 = func_0x00010009ef90();
  if (cVar2 == '\0') {
    return 0;
  }
  uVar1 = *(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x688) + 0x20);
  return CONCAT71((int7)(uVar1 >> 8),(param_1 & uVar1) != 0);
}

