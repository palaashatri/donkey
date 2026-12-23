// requested: vshow_hex_file
// resolved: vshow_hex_file @ 1003cc380


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void vshow_hex_file(undefined8 param_1,longlong param_2,ulonglong param_3,undefined8 param_4,
                   undefined8 param_5)

{
  code *pcVar1;
  int iVar2;
  uint uVar3;
  ulonglong uVar4;
  longlong lVar5;
  longlong lVar6;
  undefined1 *puVar7;
  undefined1 auStack_478 [32];
  undefined4 uStack_458;
  undefined1 auStack_448 [1024];
  ulonglong auStack_48 [2];
  
                    /* 0x3cc380  1884  vshow_hex_file */
  auStack_48[0] = _DAT_101fb7140 ^ (ulonglong)auStack_478;
  uVar4 = func_0x0001003bf630();
  if (uVar4 < param_3 + param_2) {
    FUN_10004a6a0(&UNK_1019c8dc8);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  lVar5 = func_0x0001015f03a0(param_3);
  qlseek(param_1,param_2,0);
  lread(param_1,lVar5,param_3);
  (*_callui)(0x17,param_4,param_5);
  if (lVar5 == 0) {
    FUN_10004bc80(&UNK_1019c8da0);
  }
  else {
    uVar4 = 0;
    uVar3 = 0;
    puVar7 = auStack_448;
    lVar6 = lVar5;
    if (param_3 != 0) {
      do {
        if ((uVar4 & 0xf) == 0) {
          iVar2 = qsnprintf(puVar7,(longlong)auStack_48 - (longlong)puVar7,&UNK_1019c8db4,
                            uVar4 & 0xffffffff);
          puVar7 = puVar7 + iVar2;
        }
        uVar3 = (uint)uVar4 & 0x8000000f;
        if ((int)uVar3 < 0) {
          uVar3 = (uVar3 - 1 | 0xfffffff0) + 1;
        }
        iVar2 = qsnprintf(puVar7,(longlong)auStack_48 - (longlong)puVar7,&UNK_1019c8dbc,
                          *(undefined1 *)((int)uVar3 + lVar6));
        uVar3 = (uint)uVar4 + 1;
        puVar7 = puVar7 + iVar2;
        uVar4 = (ulonglong)(int)uVar3;
        if ((uVar3 & 0xf) == 0) {
          FUN_1003cc140(lVar6,0x10,puVar7);
          FUN_10004bc80(&UNK_10198f5c8,auStack_448);
          lVar6 = lVar6 + 0x10;
          puVar7 = auStack_448;
        }
      } while (uVar4 < param_3);
    }
    uVar3 = uVar3 & 0x8000000f;
    if ((int)uVar3 < 0) {
      uVar3 = (uVar3 - 1 | 0xfffffff0) + 1;
    }
    if (uVar3 != 0) {
      uStack_458 = 0x20;
      iVar2 = qsnprintf(puVar7,(longlong)auStack_48 - (longlong)puVar7,&UNK_1019b53cc,
                        (0x10 - uVar3) * 3);
      FUN_1003cc140(lVar6,uVar3,puVar7 + iVar2);
      FUN_10004bc80(&UNK_10198f5c8,auStack_448);
    }
  }
  func_0x0001015ef9d4(lVar5);
  FUN_1015efaf0(auStack_48[0] ^ (ulonglong)auStack_478);
  return;
}

