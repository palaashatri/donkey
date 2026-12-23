// requested: qstrncpy
// resolved: qstrncpy @ 1003b4320


char * qstrncpy(char *param_1,char *param_2,longlong param_3)

{
  char cVar1;
  code *pcVar2;
  char *pcVar3;
  
                    /* 0x3b4320  1440  qstrncpy */
  if (param_3 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar2 = (code *)swi(3);
      pcVar3 = (char *)(*pcVar2)();
      return pcVar3;
    }
    pcVar2 = (code *)swi(3);
    pcVar3 = (char *)(*pcVar2)();
    return pcVar3;
  }
  if (param_1 + param_3 <= param_1) {
    if (under_debugger == '\0') {
      interr(0x208);
      pcVar2 = (code *)swi(3);
      pcVar3 = (char *)(*pcVar2)();
      return pcVar3;
    }
    pcVar2 = (code *)swi(3);
    pcVar3 = (char *)(*pcVar2)();
    return pcVar3;
  }
  pcVar3 = param_1;
  while( true ) {
    if (pcVar3 == param_1 + param_3 + -1) {
      *pcVar3 = '\0';
      return param_1;
    }
    cVar1 = *param_2;
    param_2 = param_2 + 1;
    *pcVar3 = cVar1;
    if (cVar1 == '\0') break;
    pcVar3 = pcVar3 + 1;
  }
  return param_1;
}

