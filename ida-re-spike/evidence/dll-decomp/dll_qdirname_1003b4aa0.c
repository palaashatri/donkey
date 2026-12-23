// requested: qdirname
// resolved: qdirname @ 1003b4aa0


undefined8 qdirname(char *param_1,ulonglong param_2,char *param_3)

{
  int iVar1;
  char *pcVar2;
  char *pcVar3;
  ulonglong uVar4;
  
                    /* 0x3b4aa0  1350  qdirname */
  if ((param_3 != (char *)0x0) && ((param_1 == (char *)0x0 || (1 < param_2)))) {
    pcVar2 = (char *)func_0x0001015f0dd8(param_3,0x2f);
    pcVar3 = (char *)func_0x0001015f0dd8(param_3,0x5c);
    if (pcVar3 < pcVar2) {
      pcVar3 = pcVar2;
    }
    if (pcVar3 != (char *)0x0) {
      if ((param_3 < pcVar3) && (pcVar3[-1] == ':')) {
        pcVar3 = pcVar3 + 1;
      }
code_r0x0001003b4b2c:
      uVar4 = param_2 - 1;
      if ((ulonglong)((longlong)pcVar3 - (longlong)param_3) < param_2) {
        uVar4 = (longlong)pcVar3 - (longlong)param_3;
      }
      if (uVar4 == 0) {
        if ((*pcVar3 == '/') || (*pcVar3 == '\\')) {
          uVar4 = 1;
        }
      }
      if (param_1 != (char *)0x0) {
        if (param_1 != param_3) {
          func_0x0001015f0de4(param_1,param_3,uVar4);
        }
        param_1[uVar4] = '\0';
      }
      return 1;
    }
    if (param_3[1] == ':') {
      iVar1 = tolower(*param_3);
      if (iVar1 - 0x61U < 0x1a) {
        pcVar3 = param_3 + 2;
        goto code_r0x0001003b4b2c;
      }
    }
    if (param_1 != (char *)0x0) {
      param_1[0] = '.';
      param_1[1] = '\0';
    }
  }
  return 0;
}

