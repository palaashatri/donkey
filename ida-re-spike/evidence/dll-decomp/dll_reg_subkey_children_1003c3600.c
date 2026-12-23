// requested: reg_subkey_children
// resolved: reg_subkey_children @ 1003c3600


undefined1 reg_subkey_children(undefined8 param_1,undefined8 param_2,undefined1 param_3)

{
  undefined1 uVar1;
  int iVar2;
  undefined8 *apuStack_18 [2];
  
                    /* 0x3c3600  1533  reg_subkey_children */
  FUN_1003c19c0(apuStack_18,0,param_2,0);
  uVar1 = FUN_1003c1ce0(apuStack_18,param_1,param_3);
  if (apuStack_18[0][0x123] != 0) {
    RegCloseKey();
  }
  apuStack_18[0][0x123] = 0;
  if ((*(int *)(apuStack_18[0] + 0x124) != 0) &&
     (iVar2 = *(int *)(apuStack_18[0] + 0x124) + -1, *(int *)(apuStack_18[0] + 0x124) = iVar2,
     iVar2 == 0)) {
    ReleaseMutex(apuStack_18[0][0x122]);
    qmutex_unlock(*apuStack_18[0]);
  }
  return uVar1;
}

