// requested: vault_is_valid_name
// resolved: vault_is_valid_name @ 10194f070


ulonglong vault_is_valid_name(byte *param_1,ulonglong param_2)

{
  byte bVar1;
  ulonglong in_RAX;
  byte *pbVar2;
  
                    /* 0x194f070  1859  vault_is_valid_name */
  if (param_1 != (byte *)0x0) {
    bVar1 = *param_1;
    pbVar2 = param_1 + 1;
    if (((('`' < (char)bVar1) && ((char)bVar1 < '{')) ||
        (in_RAX = (ulonglong)(bVar1 - 0x41), (byte)(bVar1 - 0x41) < 0x1a)) || (bVar1 == 0x5f)) {
      bVar1 = *pbVar2;
      while( true ) {
        if (bVar1 == 0) {
          return (ulonglong)((ulonglong)((longlong)pbVar2 - (longlong)param_1) <= param_2);
        }
        pbVar2 = pbVar2 + 1;
        if (((0x39 < (byte)(bVar1 - 0x41)) ||
            ((0x3ffffff43ffffffU >> ((ulonglong)(bVar1 - 0x41) & 0x3f) & 1) == 0)) &&
           ((bVar1 != 0x2d && (in_RAX = 0, 9 < (byte)(bVar1 - 0x30))))) break;
        bVar1 = *pbVar2;
      }
    }
  }
  return in_RAX & 0xffffffffffffff00;
}

