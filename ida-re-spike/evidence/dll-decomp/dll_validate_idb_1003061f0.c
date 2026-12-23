// requested: validate_idb
// resolved: validate_idb @ 1003061f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void validate_idb(byte param_1)

{
  undefined8 uVar1;
  int iVar2;
  longlong lVar3;
  bool bVar4;
  byte bVar5;
  undefined **ppuVar6;
  undefined *puVar7;
  undefined *puVar8;
  undefined1 auStack_128 [32];
  code *pcStack_108;
  undefined *puStack_f8;
  longlong lStack_f0;
  undefined8 uStack_e8;
  undefined1 auStack_d8 [144];
  undefined4 uStack_48;
  ulonglong uStack_38;
  
                    /* 0x3061f0  1849  validate_idb */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_128;
  bVar5 = param_1 & 4;
  uVar1 = puRam0000000101fddb40[0xcd];
  puVar7 = &UNK_10198c24b;
  if (puRam0000000101fddb40[1] != 0) {
    puVar7 = (undefined *)*puRam0000000101fddb40;
  }
  pcStack_108 = FUN_10002e400;
  FUN_1015efb3c(auStack_d8,0x18,6,&UNK_10002a520);
  uStack_48 = 0;
  if (bVar5 == 0) {
    FUN_100056c60(&UNK_10199aef8,puVar7);
  }
  puStack_f8 = (undefined *)0x0;
  lStack_f0 = 0;
  uStack_e8 = 0;
  ppuVar6 = &puStack_f8;
  if ((param_1 & 2) == 0) {
    ppuVar6 = (undefined **)0x0;
  }
  lVar3 = FUN_1003044c0(uVar1,auStack_d8,bVar5 != 0,ppuVar6);
  if (bVar5 == 0) {
    (*_callui)(0x18,10,0,&callui);
  }
  if (lVar3 != 0) {
    bVar4 = (bool)(param_1 & 1);
    if ((param_1 & 2) != 0) {
      puVar8 = &UNK_10198c24b;
      if (lStack_f0 != 0) {
        puVar8 = puStack_f8;
      }
      iVar2 = FUN_100049950(1,&UNK_1019bc080,puVar8);
      bVar4 = iVar2 == 1;
    }
    if (bVar4 != false) {
      if (bVar5 == 0) {
        FUN_100056c60(&UNK_1019bc0c8,puVar7);
        FUN_100303b30(uVar1,auStack_d8);
        (*_callui)(0x18,10,0,&callui);
      }
      else {
        FUN_100303b30(uVar1,auStack_d8);
      }
    }
  }
  if (puStack_f8 != (undefined *)0x0) {
    lStack_f0 = 0;
    func_0x0001003afc60();
    puStack_f8 = (undefined *)0x0;
    uStack_e8 = 0;
  }
  FUN_1015efbac(auStack_d8,0x18,6,FUN_10002e400);
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_128);
  return;
}

