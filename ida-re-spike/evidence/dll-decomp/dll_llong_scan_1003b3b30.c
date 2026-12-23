// requested: llong_scan
// resolved: llong_scan @ 1003b3b30


longlong llong_scan(char *param_1,int param_2,undefined8 *param_3)

{
  char cVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  longlong lVar5;
  
                    /* 0x3b3b30  1070  llong_scan */
  lVar5 = 0;
  while( true ) {
    cVar1 = *param_1;
    uVar4 = (uint)cVar1;
    if ((uVar4 & 0xffffff80) != 0) break;
    iVar2 = isalnum(cVar1);
    if (iVar2 == 0) break;
    if ('9' < cVar1) {
      uVar3 = uVar4 - 0x20;
      if (cVar1 < 'a') {
        uVar3 = uVar4;
      }
      uVar4 = uVar3 - 7;
    }
    if (param_2 <= (int)(uVar4 - 0x30)) break;
    param_1 = param_1 + 1;
    lVar5 = (longlong)(int)(uVar4 - 0x30) + param_2 * lVar5;
  }
  if (param_3 != (undefined8 *)0x0) {
    *param_3 = param_1;
  }
  return lVar5;
}

