// requested: get_basic_file_type
// resolved: get_basic_file_type @ 10025dfb0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_basic_file_type(undefined8 param_1)

{
  int iVar1;
  longlong lVar2;
  longlong lVar3;
  uint uVar4;
  undefined1 auStack_58 [32];
  byte abStack_38 [32];
  ulonglong uStack_18;
  
                    /* 0x25dfb0  536  get_basic_file_type */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_58;
  qlseek(param_1,0,0);
  lVar2 = func_0x0001003bf590(param_1,abStack_38,0x1c);
  if (lVar2 == 0x1c) {
    uVar4 = 0;
    lVar2 = 0;
    do {
      lVar3 = lVar2 + 1;
      if (abStack_38[lVar2] != (&UNK_1019b2b9c)[lVar2]) {
        uVar4 = -(uint)(abStack_38[lVar2] < (byte)(&UNK_1019b2b9c)[lVar2]) | 1;
        break;
      }
      lVar2 = lVar3;
    } while (lVar3 != 4);
    if (uVar4 == 0) {
      FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_58);
      return;
    }
    iVar1 = func_0x0001015f0dde(abStack_38,&UNK_1019abcd8,8);
    if (((iVar1 == 0) || (iVar1 = func_0x0001015f0dde(abStack_38,&UNK_1019abce8,8), iVar1 == 0)) ||
       (iVar1 = func_0x0001015f0dde(abStack_38,&UNK_1019abcf8,8), iVar1 == 0)) {
      FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_58);
      return;
    }
    iVar1 = func_0x0001015f0dde(abStack_38,&UNK_1019abd08,8);
    if ((iVar1 == 0) || (iVar1 = func_0x0001015f0dde(abStack_38,&UNK_1019abd18,8), iVar1 == 0)) {
      FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_58);
      return;
    }
  }
  FUN_100207cf0(param_1);
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_58,0xf);
  return;
}

