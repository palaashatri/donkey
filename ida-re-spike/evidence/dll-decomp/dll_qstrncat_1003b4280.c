// requested: qstrncat
// resolved: qstrncat @ 1003b4280


longlong qstrncat(longlong param_1,char *param_2,longlong param_3)

{
  char cVar1;
  code *pcVar2;
  char *pcVar3;
  longlong lVar4;
  
                    /* 0x3b4280  1438  qstrncat */
  if (param_3 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar2 = (code *)swi(3);
      lVar4 = (*pcVar2)();
      return lVar4;
    }
    pcVar2 = (code *)swi(3);
    lVar4 = (*pcVar2)();
    return lVar4;
  }
  pcVar3 = (char *)func_0x0001015f0dd2(param_1,0);
  if ((char *)(param_1 + param_3) <= pcVar3) {
    if (under_debugger == '\0') {
      interr(0x208);
      pcVar2 = (code *)swi(3);
      lVar4 = (*pcVar2)();
      return lVar4;
    }
    pcVar2 = (code *)swi(3);
    lVar4 = (*pcVar2)();
    return lVar4;
  }
  while( true ) {
    if (pcVar3 == (char *)(param_1 + param_3) + -1) {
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

