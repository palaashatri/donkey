// requested: parse_dbgopts
// resolved: parse_dbgopts @ 1003c0b90


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void parse_dbgopts(longlong param_1,longlong param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  undefined1 *puVar4;
  undefined1 *puVar5;
  longlong lVar6;
  undefined1 *puVar7;
  char *pcVar8;
  undefined1 auStack_488 [32];
  undefined1 uStack_468;
  char *apcStack_460 [3];
  char acStack_448 [1024];
  ulonglong uStack_48;
  
                    /* 0x3c0b90  1270  parse_dbgopts */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_488;
  if ((param_1 == 0) || (param_2 == 0)) goto code_r0x0001003c0e0a;
  qstrncpy(acStack_448,param_2,0x400);
  apcStack_460[0] = acStack_448;
  iVar2 = 0;
  uStack_468 = 0;
  puVar7 = (undefined1 *)0x0;
  puVar4 = (undefined1 *)func_0x0001015f0dd2(acStack_448,0x40);
  if (puVar4 == (undefined1 *)0x0) {
    puVar5 = (undefined1 *)func_0x0001015f0dd2(acStack_448,0x7b);
    pcVar8 = (char *)0x0;
    puVar4 = puVar5;
    if (puVar5 != (undefined1 *)0x0) {
      puVar4 = puVar5 + 1;
      *puVar5 = 0;
      apcStack_460[0] = (char *)func_0x0001015f0dd2(puVar4,0x7d);
      if (apcStack_460[0] == (char *)0x0) goto code_r0x0001003c0e0a;
      *apcStack_460[0] = '\0';
      apcStack_460[0] = apcStack_460[0] + 1;
      if ((*apcStack_460[0] != '\0') && (*apcStack_460[0] != '+')) goto code_r0x0001003c0e0a;
    }
code_r0x0001003c0d67:
    iVar2 = 0x5d8a;
  }
  else {
    pcVar8 = puVar4 + 1;
    *puVar4 = 0;
    apcStack_460[0] = pcVar8;
    if (*pcVar8 == '[') {
      puVar5 = (undefined1 *)func_0x0001015f0dd2(pcVar8,0x5d);
      if (puVar5 == (undefined1 *)0x0) goto code_r0x0001003c0e0a;
      *pcVar8 = '\0';
      pcVar8 = puVar4 + 2;
      *puVar5 = 0;
      apcStack_460[0] = puVar5 + 1;
      puVar7 = puVar5 + 2;
      if (puVar5[2] != ':') {
        puVar7 = (undefined1 *)0x0;
      }
    }
    else {
      puVar7 = (undefined1 *)func_0x0001015f0dd2(pcVar8,0x3a);
    }
    if (puVar7 != (undefined1 *)0x0) {
      if ((-1 < (char)puVar7[1]) && (iVar1 = isdigit(puVar7[1]), iVar1 != 0)) {
        *puVar7 = 0;
        apcStack_460[0] = puVar7 + 1;
        iVar2 = atoi(puVar7 + 1);
      }
    }
    puVar4 = (undefined1 *)func_0x0001015f0dd2(acStack_448,0x7b);
    puVar5 = (undefined1 *)func_0x0001015f0dd2(acStack_448,0x3a);
    if (puVar4 == (undefined1 *)0x0) {
code_r0x0001003c0cff:
      puVar7 = (undefined1 *)0x0;
      if (puVar5 != (undefined1 *)0x0) goto code_r0x0001003c0d04;
    }
    else {
      if ((puVar5 == (undefined1 *)0x0) || (puVar4 <= puVar5)) {
        *puVar4 = 0;
        puVar4 = puVar4 + 1;
        if (puVar5 == (undefined1 *)0x0) {
          puVar5 = (undefined1 *)func_0x0001015f0dd2(puVar4,0);
        }
        if (puVar5[-1] != '}') goto code_r0x0001003c0e0a;
        puVar5[-1] = 0;
        puVar5 = (undefined1 *)func_0x0001015f0dd2(puVar5,0x3a);
        goto code_r0x0001003c0cff;
      }
      puVar4 = (undefined1 *)0x0;
code_r0x0001003c0d04:
      *puVar5 = 0;
      puVar7 = puVar5 + 1;
    }
    if (iVar2 == 0) goto code_r0x0001003c0d67;
  }
  iVar1 = -1;
  iVar3 = -1;
  puVar5 = (undefined1 *)func_0x0001015f0dd2(apcStack_460[0],0x2b);
  if (puVar5 != (undefined1 *)0x0) {
    if (((char)puVar5[1] < '\0') || (iVar3 = isdigit(puVar5[1]), iVar3 == 0)) {
      iVar3 = -1;
      if (puVar5[1] == '\0') {
        uStack_468 = 1;
        *puVar5 = 0;
      }
    }
    else {
      uStack_468 = 1;
      *puVar5 = 0;
      iVar3 = strtoul(puVar5 + 1,apcStack_460,10);
      if (iVar3 == -1) goto code_r0x0001003c0e0a;
      iVar1 = -1;
      if (*apcStack_460[0] == ',') {
        apcStack_460[0] = apcStack_460[0] + 1;
        iVar1 = strtoul(apcStack_460[0],apcStack_460,10);
        if (iVar1 == -1) goto code_r0x0001003c0e0a;
      }
      if (*apcStack_460[0] != '\0') goto code_r0x0001003c0e0a;
    }
  }
  lVar6 = func_0x0001015f0e20(acStack_448);
  if (lVar6 == 0) {
    *(undefined8 *)(param_1 + 8) = 0;
  }
  else {
    FUN_10002b4d0(param_1,acStack_448,lVar6);
  }
  if ((pcVar8 == (char *)0x0) || (lVar6 = func_0x0001015f0e20(pcVar8), lVar6 == 0)) {
    *(undefined8 *)(param_1 + 0x38) = 0;
  }
  else {
    FUN_10002b4d0(param_1 + 0x30,pcVar8,lVar6);
  }
  if ((puVar7 == (undefined1 *)0x0) || (lVar6 = func_0x0001015f0e20(puVar7), lVar6 == 0)) {
    *(undefined8 *)(param_1 + 0x50) = 0;
  }
  else {
    FUN_10002b4d0(param_1 + 0x48,puVar7,lVar6);
  }
  if ((puVar4 == (undefined1 *)0x0) || (lVar6 = func_0x0001015f0e20(puVar4), lVar6 == 0)) {
    *(undefined8 *)(param_1 + 0x20) = 0;
  }
  else {
    FUN_10002b4d0(param_1 + 0x18,puVar4,lVar6);
  }
  *(undefined1 *)(param_1 + 0x6c) = uStack_468;
  *(int *)(param_1 + 0x60) = iVar2;
  *(int *)(param_1 + 100) = iVar3;
  *(int *)(param_1 + 0x68) = iVar1;
code_r0x0001003c0e0a:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_488);
  return;
}

