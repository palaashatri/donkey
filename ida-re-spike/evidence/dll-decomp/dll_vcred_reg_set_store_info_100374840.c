// requested: vcred_reg_set_store_info
// resolved: vcred_reg_set_store_info @ 100374840


ulonglong vcred_reg_set_store_info(byte param_1)

{
  code *pcVar1;
  int iVar2;
  ulonglong uVar3;
  uint uVar4;
  uint uVar5;
  uint auStackX_10 [2];
  undefined8 *puStack_38;
  byte bStack_30;
  char cStack_2c;
  uint *puStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  
                    /* 0x374840  1868  vcred_reg_set_store_info */
  uVar4 = (uint)param_1;
  uVar5 = (uint)param_1;
  FUN_1003c19c0(&puStack_38,&UNK_1019c23f8,0,1);
  auStackX_10[0] = uVar5;
  if ((bStack_30 & 1) == 0) {
    if (cStack_2c == '\0') {
      puStack_28 = (uint *)0x0;
      uStack_20 = 0;
      uStack_18 = 0;
      iVar2 = FUN_1003c24e0(puStack_38,&puStack_28);
      if (iVar2 == 4) {
        uVar4 = *puStack_28;
      }
      if (puStack_28 != (uint *)0x0) {
        uStack_20 = 0;
        qfree();
      }
    }
  }
  else if ((*(char *)((longlong)puStack_38 + 0x50c) != '\0') &&
          (iVar2 = RegSetValueExA(puStack_38[0x123],(char *)((longlong)puStack_38 + 0x50c),0,4,
                                  auStackX_10,4), iVar2 != 0)) {
    FUN_1003c27e0(iVar2);
    pcVar1 = (code *)swi(3);
    uVar3 = (*pcVar1)();
    return uVar3;
  }
  if (puStack_38[0x123] != 0) {
    RegCloseKey();
  }
  puStack_38[0x123] = 0;
  if ((*(int *)(puStack_38 + 0x124) != 0) &&
     (iVar2 = *(int *)(puStack_38 + 0x124) + -1, *(int *)(puStack_38 + 0x124) = iVar2, iVar2 == 0))
  {
    ReleaseMutex(puStack_38[0x122]);
    qmutex_unlock(*puStack_38);
  }
  return (ulonglong)uVar4;
}

