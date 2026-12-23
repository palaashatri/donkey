// requested: reg_bin_op
// resolved: reg_bin_op @ 1003c2f00


undefined1
reg_bin_op(undefined8 param_1,undefined1 param_2,undefined8 param_3,undefined8 param_4,
          undefined8 param_5,undefined4 param_6)

{
  undefined1 uVar1;
  int iVar2;
  undefined8 *apuStack_18 [2];
  
                    /* 0x3c2f00  1510  reg_bin_op */
  FUN_1003c19c0(apuStack_18,param_1,param_5,param_2);
  uVar1 = FUN_1003c2090(apuStack_18,param_3,param_4,param_6);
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

