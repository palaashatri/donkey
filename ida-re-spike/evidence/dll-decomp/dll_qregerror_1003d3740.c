// requested: qregerror
// resolved: qregerror @ 1003d3740


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qregerror(int param_1,longlong param_2,longlong param_3,char *param_4)

{
  bool bVar1;
  int iVar2;
  char *pcVar3;
  char *pcVar4;
  longlong lVar5;
  undefined1 auStack_68 [32];
  char acStack_48 [22];
  undefined1 uStack_32;
  ulonglong uStack_30;
  
                    /* 0x3d3740  1412  qregerror */
  uStack_30 = _DAT_101fb7140 ^ (ulonglong)auStack_68;
  pcVar3 = (char *)0x0;
  bVar1 = false;
  if (param_1 - 1U < 0x11) {
    pcVar4 = *(char **)(&UNK_1019cbc00 + (longlong)param_1 * 8);
  }
  else {
    pcVar4 = "unknown error code";
  }
  if ((*(longlong *)(param_2 + 0x18) != 0) &&
     (*(longlong *)(*(longlong *)(param_2 + 0x18) + 0x20) != -1)) {
    iVar2 = FUN_1004079c0(acStack_48,0x17,&UNK_1019cbde8);
    if (iVar2 - 1U < 0x16) {
      bVar1 = true;
      uStack_32 = 0;
    }
  }
  if (*pcVar4 != '\0') {
    lVar5 = param_3 - (longlong)pcVar4;
    do {
      if (pcVar4 + lVar5 + (1 - param_3) < param_4) {
        pcVar4[lVar5] = *pcVar4;
      }
      pcVar4 = pcVar4 + 1;
      pcVar3 = pcVar3 + 1;
    } while (*pcVar4 != '\0');
  }
  if ((bVar1) && (acStack_48[0] != '\0')) {
    lVar5 = -(longlong)pcVar3;
    pcVar4 = pcVar3 + param_3;
    do {
      if (pcVar4 + (1 - param_3) < param_4) {
        *pcVar4 = pcVar3[(longlong)(acStack_48 + lVar5)];
      }
      pcVar3 = pcVar3 + 1;
      pcVar4 = pcVar4 + 1;
    } while (pcVar3[(longlong)(acStack_48 + lVar5)] != '\0');
  }
  if (param_4 != (char *)0x0) {
    if (param_4 <= pcVar3) {
      pcVar3 = param_4 + -1;
    }
    pcVar3[param_3] = '\0';
  }
  FUN_1015efaf0(uStack_30 ^ (ulonglong)auStack_68);
  return;
}

