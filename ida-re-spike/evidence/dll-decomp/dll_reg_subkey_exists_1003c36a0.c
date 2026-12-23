// requested: reg_subkey_exists
// resolved: reg_subkey_exists @ 1003c36a0


bool reg_subkey_exists(undefined8 param_1)

{
  int iVar1;
  undefined8 *puStack_18;
  char cStack_c;
  
                    /* 0x3c36a0  1534  reg_subkey_exists */
  FUN_1003c19c0(&puStack_18,0,param_1,0);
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
  return cStack_c == '\0';
}

