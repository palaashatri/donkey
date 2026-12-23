// requested: vshow_hex
// resolved: vshow_hex @ 1003cc1d0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void vshow_hex(longlong param_1,ulonglong param_2,undefined8 param_3,undefined8 param_4)

{
  int iVar1;
  uint uVar2;
  ulonglong uVar3;
  undefined1 *puVar4;
  undefined1 auStack_468 [32];
  undefined4 uStack_448;
  undefined1 auStack_438 [1024];
  ulonglong auStack_38 [2];
  
                    /* 0x3cc1d0  1883  vshow_hex */
  auStack_38[0] = _DAT_101fb7140 ^ (ulonglong)auStack_468;
  (*_callui)(0x17,param_3,param_4);
  if (param_1 == 0) {
    FUN_10004bc80(&UNK_1019c8da0);
  }
  else {
    uVar3 = 0;
    uVar2 = 0;
    puVar4 = auStack_438;
    if (param_2 != 0) {
      do {
        if ((uVar3 & 0xf) == 0) {
          iVar1 = qsnprintf(puVar4,(longlong)auStack_38 - (longlong)puVar4,&UNK_1019c8db4,
                            uVar3 & 0xffffffff);
          puVar4 = puVar4 + iVar1;
        }
        uVar2 = (uint)uVar3 & 0x8000000f;
        if ((int)uVar2 < 0) {
          uVar2 = (uVar2 - 1 | 0xfffffff0) + 1;
        }
        iVar1 = qsnprintf(puVar4,(longlong)auStack_38 - (longlong)puVar4,&UNK_1019c8dbc,
                          *(undefined1 *)((int)uVar2 + param_1));
        uVar2 = (uint)uVar3 + 1;
        puVar4 = puVar4 + iVar1;
        uVar3 = (ulonglong)(int)uVar2;
        if ((uVar2 & 0xf) == 0) {
          FUN_1003cc140(param_1,0x10,puVar4);
          FUN_10004bc80(&UNK_10198f5c8,auStack_438);
          param_1 = param_1 + 0x10;
          puVar4 = auStack_438;
        }
      } while (uVar3 < param_2);
    }
    uVar2 = uVar2 & 0x8000000f;
    if ((int)uVar2 < 0) {
      uVar2 = (uVar2 - 1 | 0xfffffff0) + 1;
    }
    if (uVar2 != 0) {
      uStack_448 = 0x20;
      iVar1 = qsnprintf(puVar4,(longlong)auStack_38 - (longlong)puVar4,&UNK_1019b53cc,
                        (0x10 - uVar2) * 3);
      FUN_1003cc140(param_1,uVar2,puVar4 + iVar1);
      FUN_10004bc80(&UNK_10198f5c8,auStack_438);
    }
  }
  FUN_1015efaf0(auStack_38[0] ^ (ulonglong)auStack_468);
  return;
}

