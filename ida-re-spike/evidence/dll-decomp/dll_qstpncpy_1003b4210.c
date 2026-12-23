// requested: qstpncpy
// resolved: qstpncpy @ 1003b4210


char * qstpncpy(char *param_1,char *param_2,longlong param_3)

{
  char cVar1;
  code *pcVar2;
  char *pcVar3;
  
                    /* 0x3b4210  1428  qstpncpy */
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
  pcVar3 = param_1 + param_3;
  if (pcVar3 <= param_1) {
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
  while( true ) {
    if (param_1 == pcVar3 + -1) {
      *param_1 = '\0';
      return param_1;
    }
    cVar1 = *param_2;
    param_2 = param_2 + 1;
    *param_1 = cVar1;
    if (cVar1 == '\0') break;
    param_1 = param_1 + 1;
  }
  return param_1;
}

