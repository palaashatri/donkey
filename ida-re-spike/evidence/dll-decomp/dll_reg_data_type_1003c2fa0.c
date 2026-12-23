// requested: reg_data_type
// resolved: reg_data_type @ 1003c2fa0


bool reg_data_type(int *param_1)

{
  int iVar1;
  bool bVar2;
  int aiStackX_8 [2];
  undefined8 *puStack_18;
  char cStack_c;
  
                    /* 0x3c2fa0  1511  reg_data_type */
  FUN_1003c19c0();
  bVar2 = cStack_c == '\0';
  aiStackX_8[0] = -1;
  if (cStack_c == '\0') {
    iVar1 = RegQueryValueExA(puStack_18[0x123],(longlong)puStack_18 + 0x50c,0,aiStackX_8,0,0);
    bVar2 = iVar1 == 0;
  }
  if (param_1 != (int *)0x0) {
    iVar1 = 0;
    if ((bVar2 != false) && (((aiStackX_8[0] == 1 || (aiStackX_8[0] == 3)) || (aiStackX_8[0] == 4)))
       ) {
      iVar1 = aiStackX_8[0];
    }
    *param_1 = iVar1;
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

