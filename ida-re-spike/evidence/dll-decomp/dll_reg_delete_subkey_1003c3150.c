// requested: reg_delete_subkey
// resolved: reg_delete_subkey @ 1003c3150


/* WARNING: Removing unreachable block (ram,0x0001003c275f) */

ulonglong reg_delete_subkey(char *param_1)

{
  ulonglong uVar1;
  ulonglong in_RAX;
  int iVar2;
  bool bVar3;
  undefined8 *puStack_18;
  char cStack_c;
  
  if ((param_1 == (char *)0x0) || (*param_1 == '\0')) {
    uVar1 = in_RAX & 0xffffffffffffff00;
  }
  else {
    FUN_1003c19c0(&puStack_18,0,0,3);
    bVar3 = true;
    if (cStack_c == '\0') {
      *(undefined1 *)((longlong)puStack_18 + 0x60c) = 0;
      if (*param_1 != '\0') {
        FUN_1003c1fc0(puStack_18,param_1,1);
      }
      iVar2 = RegDeleteKeyA(puStack_18[0x123],(longlong)puStack_18 + 0x60c);
      bVar3 = iVar2 == 0;
    }
    if (puStack_18[0x123] != 0) {
      RegCloseKey();
    }
    puStack_18[0x123] = 0;
    if ((*(int *)(puStack_18 + 0x124) != 0) &&
       (iVar2 = *(int *)(puStack_18 + 0x124) + -1, *(int *)(puStack_18 + 0x124) = iVar2, iVar2 == 0)
       ) {
      ReleaseMutex(puStack_18[0x122]);
      qmutex_unlock(*puStack_18);
    }
    uVar1 = (ulonglong)bVar3;
  }
  return uVar1;
}

