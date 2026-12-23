// requested: qstrtok
// resolved: qstrtok @ 1003aff10


char * qstrtok(longlong param_1,undefined8 param_2,longlong *param_3)

{
  longlong lVar1;
  undefined1 *puVar2;
  char *pcVar3;
  
                    /* 0x3aff10  1442  qstrtok */
  if (param_1 == 0) {
    param_1 = *param_3;
  }
  lVar1 = func_0x0001015f0e44(param_1);
  pcVar3 = (char *)(param_1 + lVar1);
  if (*pcVar3 == '\0') {
    return (char *)0x0;
  }
  puVar2 = (undefined1 *)func_0x0001015f0e50(pcVar3,param_2);
  if (puVar2 == (undefined1 *)0x0) {
    puVar2 = (undefined1 *)func_0x0001015f0dd2(pcVar3,0);
  }
  else {
    *puVar2 = 0;
    puVar2 = puVar2 + 1;
  }
  *param_3 = (longlong)puVar2;
  return pcVar3;
}

