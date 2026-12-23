// requested: reg_exists
// resolved: reg_exists @ 1003c3170


bool reg_exists(undefined8 param_1,undefined8 param_2)

{
  int iVar1;
  bool bVar2;
  undefined4 auStackX_18 [4];
  undefined8 *puStack_18;
  char cStack_c;
  
                    /* 0x3c3170  1515  reg_exists */
  FUN_1003c19c0(&puStack_18,param_1,param_2,0);
  bVar2 = cStack_c == '\0';
  auStackX_18[0] = 0xffffffff;
  if (cStack_c == '\0') {
    iVar1 = RegQueryValueExA(puStack_18[0x123],(longlong)puStack_18 + 0x50c,0,auStackX_18,0,0);
    bVar2 = iVar1 == 0;
  }
  if (puStack_18[0x123] != 0) {
    RegCloseKey();
  }
  puStack_18[0x123] = 0;
  if (*(int *)(puStack_18 + 0x124) != 0) {
    iVar1 = *(int *)(puStack_18 + 0x124) + -1;
    *(int *)(puStack_18 + 0x124) = iVar1;
    if (iVar1 == 0) {
      ReleaseMutex(puStack_18[0x122]);
      qmutex_unlock(*puStack_18);
    }
  }
  return bVar2;
}

