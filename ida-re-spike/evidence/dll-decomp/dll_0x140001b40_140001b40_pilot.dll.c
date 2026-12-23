// requested: 0x140001b40
// resolved: FUN_140001b40 @ 140001b40


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001b40(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  int iVar1;
  longlong lVar2;
  longlong lVar3;
  undefined *puVar4;
  undefined1 auStack_78 [32];
  undefined *puStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  undefined1 auStack_38 [16];
  ulonglong uStack_28;
  
  uStack_28 = _DAT_140007040 ^ (ulonglong)auStack_78;
  iVar1 = FUN_140002860(param_3);
  if (iVar1 != 0) {
    if (iRam00000001400070c0 == 1) {
      if (iVar1 == 2) {
        FUN_140002180(param_1,&UNK_140005650,0x1c);
        FUN_140002180(param_2,&UNK_140005670,3);
        lVar2 = func_0x000140003354(1,auStack_38,0x10);
        if (lVar2 == 0) {
          auStack_38[0] = 0;
        }
        puStack_58 = (undefined *)0x0;
        lStack_50 = 0;
        uStack_48 = 0;
        lVar3 = func_0x00014000432a(auStack_38);
        lVar2 = lVar3 + 1;
        puVar4 = (undefined *)0x0;
        if (lVar2 != 0) {
          puVar4 = (undefined *)func_0x000140003348(&puStack_58,0,lVar2,1);
          puStack_58 = puVar4;
        }
        lStack_50 = lVar2;
        func_0x00014000430c(puVar4,auStack_38,lVar3);
        puStack_58[lVar3] = 0;
        puVar4 = &UNK_140005745;
        if (lStack_50 != 0) {
          puVar4 = puStack_58;
        }
        _strnicmp(puVar4,&UNK_140005670,3);
        if (puStack_58 != (undefined *)0x0) {
          lStack_50 = 0;
          func_0x00014000333c();
        }
      }
    }
    else {
      iRam00000001400070c0 = iRam00000001400070c0 + 1;
      FUN_140002180(param_1,&UNK_140005728,0x1c);
      FUN_140002180(param_2,&UNK_140005674,3);
      func_0x000140003354(1,auStack_38,0x10);
      iVar1 = _strnicmp(auStack_38,&UNK_140005674,3);
      if ((((((iVar1 != 0) && (iVar1 = _strnicmp(auStack_38,&UNK_1400056d4,5), iVar1 != 0)) &&
            (iVar1 = _strnicmp(auStack_38,&UNK_1400056dc,5), iVar1 != 0)) &&
           ((iVar1 = _strnicmp(auStack_38,&UNK_1400056e4,5), iVar1 != 0 &&
            (iVar1 = _strnicmp(auStack_38,&UNK_1400056ec,5), iVar1 != 0)))) &&
          ((iVar1 = _strnicmp(auStack_38,&UNK_1400056f4,5), iVar1 != 0 &&
           ((iVar1 = _strnicmp(auStack_38,&UNK_1400056fc,5), iVar1 != 0 &&
            (iVar1 = _strnicmp(auStack_38,&UNK_140005704,5), iVar1 != 0)))))) &&
         (iVar1 = _strnicmp(auStack_38,&UNK_14000570c,5), iVar1 != 0)) {
        _strnicmp(auStack_38,&UNK_140005718,8);
      }
    }
  }
  FUN_140003550(uStack_28 ^ (ulonglong)auStack_78);
  return;
}

