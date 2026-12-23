// requested: atoea
// resolved: atoea @ 101938470


bool atoea(longlong *param_1,char *param_2)

{
  bool bVar1;
  int iVar2;
  char *pcVar3;
  undefined4 uVar4;
  
  for (; -1 < *param_2; param_2 = param_2 + 1) {
    iVar2 = isspace(*param_2);
    if (iVar2 == 0) break;
  }
  bVar1 = false;
  if (*param_2 == '-') {
    bVar1 = true;
  }
  else if (*param_2 != '+') goto code_r0x0001019384c0;
  do {
    param_2 = param_2 + 1;
code_r0x0001019384c0:
    if (*param_2 < '\0') break;
    iVar2 = isspace(*param_2);
  } while (iVar2 != 0);
  uVar4 = 10;
  pcVar3 = param_2;
  if (*param_2 == '0') {
    pcVar3 = param_2 + 1;
    uVar4 = 8;
    iVar2 = tolower(param_2[1]);
    if (iVar2 == 0x78) {
      uVar4 = 0x10;
    }
    else {
      if (iVar2 != 0x62) goto code_r0x000101938508;
      uVar4 = 2;
    }
    pcVar3 = param_2 + 2;
  }
code_r0x000101938508:
  pcVar3 = (char *)FUN_101936fe0(pcVar3,param_1,uVar4);
  if (bVar1) {
    *param_1 = -*param_1;
  }
  while( true ) {
    if (*pcVar3 < '\0') break;
    iVar2 = isspace(*pcVar3);
    if (iVar2 == 0) break;
    pcVar3 = pcVar3 + 1;
  }
  return *pcVar3 == '\0';
}

