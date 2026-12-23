// requested: stristr
// resolved: stristr @ 1003bf6b0


char * stristr(char *param_1,undefined1 *param_2)

{
  char cVar1;
  int iVar2;
  int iVar3;
  undefined8 uVar4;
  char *pcVar5;
  
                    /* 0x3bf6b0  1752  stristr */
  iVar2 = toupper(*param_2);
  uVar4 = func_0x0001015f0e20(param_2 + 1);
  cVar1 = *param_1;
  while( true ) {
    if (cVar1 == '\0') {
      return (char *)0x0;
    }
    pcVar5 = param_1 + 1;
    iVar3 = toupper(cVar1);
    if ((iVar3 == iVar2) && (iVar3 = _strnicmp(pcVar5,param_2 + 1,uVar4), iVar3 == 0)) break;
    cVar1 = *pcVar5;
    param_1 = pcVar5;
  }
  return param_1;
}

