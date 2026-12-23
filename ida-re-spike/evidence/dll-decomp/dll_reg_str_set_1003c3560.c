// requested: reg_str_set
// resolved: reg_str_set @ 1003c3560


void reg_str_set(undefined8 param_1,undefined8 param_2,longlong param_3)

{
  undefined4 uVar1;
  int iVar2;
  undefined8 *apuStack_18 [2];
  
                    /* 0x3c3560  1532  reg_str_set */
  FUN_1003c19c0(apuStack_18,param_1,param_2,1);
  if (param_3 != 0) {
    uVar1 = func_0x0001015f0e20(param_3);
    FUN_1003c2dd0(apuStack_18[0],1,param_3,uVar1);
  }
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
  return;
}

