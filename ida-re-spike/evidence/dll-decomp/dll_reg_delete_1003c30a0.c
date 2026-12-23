// requested: reg_delete
// resolved: reg_delete @ 1003c30a0


bool reg_delete(undefined8 param_1,undefined8 param_2)

{
  int iVar1;
  bool bVar2;
  undefined8 *puStack_18;
  char cStack_c;
  
                    /* 0x3c30a0  1512  reg_delete */
  FUN_1003c19c0(&puStack_18,param_1,param_2,3);
  bVar2 = true;
  if (cStack_c == '\0') {
    iVar1 = RegDeleteValueA(puStack_18[0x123],(longlong)puStack_18 + 0x50c);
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

