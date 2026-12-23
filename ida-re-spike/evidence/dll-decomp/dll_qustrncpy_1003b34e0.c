// requested: qustrncpy
// resolved: qustrncpy @ 1003b34e0


ulonglong qustrncpy(char *param_1,char *param_2,longlong param_3)

{
  char cVar1;
  byte bVar2;
  code *pcVar3;
  char *pcVar4;
  ulonglong uVar5;
  char *pcVar6;
  char *pcVar7;
  char *apcStackX_18 [2];
  
                    /* 0x3b34e0  1461  qustrncpy */
  if (param_3 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar3 = (code *)swi(3);
      uVar5 = (*pcVar3)();
      return uVar5;
    }
    pcVar3 = (code *)swi(3);
    uVar5 = (*pcVar3)();
    return uVar5;
  }
  if (param_3 == 0) {
    if (under_debugger == '\0') {
      interr(0x602);
      pcVar3 = (code *)swi(3);
      uVar5 = (*pcVar3)();
      return uVar5;
    }
    pcVar3 = (code *)swi(3);
    uVar5 = (*pcVar3)();
    return uVar5;
  }
  cVar1 = *param_2;
  pcVar7 = param_1 + param_3;
  *param_1 = cVar1;
  pcVar4 = param_1;
  while( true ) {
    if (cVar1 == '\0') {
      return 1;
    }
    uVar5 = 0;
    param_2 = param_2 + 1;
    pcVar6 = pcVar4 + 1;
    if (pcVar6 == pcVar7) break;
    cVar1 = *param_2;
    *pcVar6 = cVar1;
    pcVar4 = pcVar6;
  }
  *pcVar4 = '\0';
  if ((param_1 < pcVar4) && (bVar2 = pcVar4[-1], (char)bVar2 < '\0')) {
    if (param_1 < pcVar7 + -4) {
      param_1 = pcVar7 + -4;
    }
    while ((pcVar7 = pcVar4 + -1, (bVar2 & 0xc0) == 0x80 && (param_1 < pcVar7))) {
      bVar2 = pcVar4[-2];
      pcVar4 = pcVar7;
    }
    apcStackX_18[0] = pcVar7;
    uVar5 = get_utf8_char(apcStackX_18);
    if ((int)uVar5 == -1) {
      *pcVar7 = '\0';
    }
  }
  return uVar5 & 0xffffffffffffff00;
}

