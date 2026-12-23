// requested: vault_is_valid_email
// resolved: vault_is_valid_email @ 10194ef40


ulonglong vault_is_valid_email(char *param_1)

{
  byte bVar1;
  char *pcVar2;
  longlong lVar3;
  char *pcVar4;
  char cVar5;
  char *pcVar6;
  
                    /* 0x194ef40  1858  vault_is_valid_email */
  pcVar2 = (char *)func_0x0001015f0dd2(param_1,0x40);
  pcVar4 = pcVar2;
  if ((((pcVar2 != (char *)0x0) && (pcVar2 != param_1)) &&
      ((longlong)pcVar2 - (longlong)param_1 < 0x41)) && (cVar5 = *param_1, cVar5 != '.')) {
    pcVar6 = param_1;
    while( true ) {
      if (((cVar5 < 'a') || ('z' < cVar5)) &&
         ((0x19 < (byte)(cVar5 + 0xbfU) && (9 < (byte)(cVar5 - 0x30U))))) {
        lVar3 = func_0x0001015f0dd2(&UNK_101e2a0f0,(int)cVar5);
        pcVar4 = (char *)0x0;
        if (lVar3 == 0) goto code_r0x00010194f05b;
      }
      pcVar6 = pcVar6 + 1;
      if (pcVar6 == pcVar2) break;
      cVar5 = *pcVar6;
    }
    bVar1 = pcVar2[1];
    pcVar2 = pcVar2 + 1;
    pcVar4 = (char *)(ulonglong)(bVar1 - 0x2d);
    if ((1 < (byte)(bVar1 - 0x2d)) && (bVar1 != 0)) {
      do {
        pcVar4 = (char *)(ulonglong)(bVar1 - 0x61);
        if ((0x19 < (byte)(bVar1 - 0x61)) &&
           ((0x2d < (byte)(bVar1 - 0x2d) ||
            ((0x3ffffff01ffbU >> ((ulonglong)(byte)(bVar1 - 0x2d) & 0x3f) & 1) == 0))))
        goto code_r0x00010194f05b;
        bVar1 = pcVar2[1];
        pcVar2 = pcVar2 + 1;
      } while (bVar1 != 0);
      if ((longlong)pcVar2 - (longlong)param_1 < 0x100) {
        pcVar4 = (char *)func_0x0001015f0dd2(param_1,0x2e);
        while( true ) {
          if (pcVar4 == (char *)0x0) {
            return 1;
          }
          if (pcVar4[1] == '.') break;
          pcVar4 = (char *)func_0x0001015f0dd2(pcVar4 + 1,0x2e);
        }
      }
    }
  }
code_r0x00010194f05b:
  return (ulonglong)pcVar4 & 0xffffffffffffff00;
}

