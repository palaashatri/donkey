// requested: qmakefile
// resolved: qmakefile @ 1003b4ec0


char * qmakefile(char *param_1,longlong param_2,char *param_3,char *param_4)

{
  char cVar1;
  code *pcVar2;
  char *pcVar3;
  char *pcVar4;
  char *pcVar5;
  char *pcVar6;
  
                    /* 0x3b4ec0  1393  qmakefile */
  if (param_2 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar2 = (code *)swi(3);
      pcVar4 = (char *)(*pcVar2)();
      return pcVar4;
    }
    pcVar2 = (code *)swi(3);
    pcVar4 = (char *)(*pcVar2)();
    return pcVar4;
  }
  if (param_1 == (char *)0x0) {
    return (char *)0x0;
  }
  if (param_3 == (char *)0x0) {
    return param_1;
  }
  pcVar4 = param_1 + param_2;
  if (param_1 == param_3) {
    pcVar3 = (char *)func_0x0001015f0dd2(param_1,0);
  }
  else {
    if (pcVar4 <= param_1) goto code_r0x0001003b4fc5;
    for (pcVar3 = param_1; pcVar3 != pcVar4 + -1; pcVar3 = pcVar3 + 1) {
      cVar1 = *param_3;
      param_3 = param_3 + 1;
      *pcVar3 = cVar1;
      if (cVar1 == '\0') goto code_r0x0001003b4f37;
    }
    *pcVar3 = '\0';
  }
code_r0x0001003b4f37:
  pcVar6 = pcVar4 + -1;
  if (param_4 == (char *)0x0) {
    return param_1;
  }
  pcVar5 = param_4 + 1;
  if (*param_4 != '.') {
    pcVar5 = param_4;
  }
  if (pcVar3[-1] != '.') {
    if (pcVar4 <= pcVar3) {
      if (under_debugger == '\0') {
        interr(0x206);
        pcVar2 = (code *)swi(3);
        pcVar4 = (char *)(*pcVar2)();
        return pcVar4;
      }
      pcVar2 = (code *)swi(3);
      pcVar4 = (char *)(*pcVar2)();
      return pcVar4;
    }
    *pcVar3 = '.';
    pcVar3 = pcVar3 + 1;
    if (pcVar3 < pcVar4) goto joined_r0x0001003b4f6c;
    *pcVar6 = '\0';
    pcVar3 = pcVar6;
  }
  if (pcVar4 <= pcVar3) {
code_r0x0001003b4fc5:
    if (under_debugger == '\0') {
      interr(0x208);
      pcVar2 = (code *)swi(3);
      pcVar4 = (char *)(*pcVar2)();
      return pcVar4;
    }
    pcVar2 = (code *)swi(3);
    pcVar4 = (char *)(*pcVar2)();
    return pcVar4;
  }
joined_r0x0001003b4f6c:
  while( true ) {
    if (pcVar3 == pcVar6) {
      *pcVar3 = '\0';
      return param_1;
    }
    cVar1 = *pcVar5;
    pcVar5 = pcVar5 + 1;
    *pcVar3 = cVar1;
    if (cVar1 == '\0') break;
    pcVar3 = pcVar3 + 1;
  }
  return param_1;
}

