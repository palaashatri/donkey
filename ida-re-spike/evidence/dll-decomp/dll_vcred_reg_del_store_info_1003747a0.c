// requested: vcred_reg_del_store_info
// resolved: vcred_reg_del_store_info @ 1003747a0


bool vcred_reg_del_store_info(void)

{
  int iVar1;
  bool bVar2;
  undefined8 *puStack_18;
  char cStack_c;
  
                    /* 0x3747a0  1866  vcred_reg_del_store_info */
  FUN_1003c19c0(&puStack_18,&UNK_1019c23f8,0,3);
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

