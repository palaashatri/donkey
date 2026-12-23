// requested: user2str
// resolved: user2str @ 1004260e0


char * user2str(char *param_1,char *param_2,longlong param_3)

{
  code *pcVar1;
  char cVar2;
  char *pcVar3;
  longlong lVar4;
  char *pcVar5;
  char *pcStackX_10;
  
                    /* 0x4260e0  1845  user2str */
  if (param_3 < 0) {
    pcStackX_10 = param_2;
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar1 = (code *)swi(3);
      pcVar3 = (char *)(*pcVar1)();
      return pcVar3;
    }
    pcVar1 = (code *)swi(3);
    pcVar3 = (char *)(*pcVar1)();
    return pcVar3;
  }
  if (param_2 == (char *)0x0) {
    return (char *)0x0;
  }
  lVar4 = 0;
  pcVar3 = param_1;
  pcVar5 = param_1;
  if (0 < param_3) {
    do {
      cVar2 = *param_2;
      pcStackX_10 = param_2 + 1;
      *pcVar3 = cVar2;
      pcVar5 = pcVar3 + 1;
      if (cVar2 == '\0') {
        return param_1;
      }
      if (cVar2 == '\\') {
        cVar2 = back_char(&pcStackX_10);
        *pcVar3 = cVar2;
      }
      lVar4 = lVar4 + 1;
      param_2 = pcStackX_10;
      pcVar3 = pcVar5;
    } while (lVar4 < param_3);
  }
  if ((lVar4 == param_3) && (0 < param_3)) {
    pcVar5[-1] = '\0';
  }
  return param_1;
}

