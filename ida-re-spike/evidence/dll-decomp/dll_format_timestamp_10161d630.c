// requested: format_timestamp
// resolved: format_timestamp @ 10161d630


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void format_timestamp(longlong param_1,longlong param_2,ulonglong param_3,ulonglong param_4)

{
  char cVar1;
  int iVar2;
  undefined2 *puVar3;
  ulonglong uVar4;
  undefined1 auStack_b8 [32];
  int iStack_98;
  undefined4 uStack_90;
  undefined *puStack_88;
  undefined4 uStack_80;
  undefined4 uStack_78;
  undefined4 uStack_70;
  undefined4 uStack_68;
  undefined4 uStack_64;
  undefined4 uStack_60;
  undefined4 uStack_5c;
  int iStack_58;
  int iStack_54;
  ulonglong uStack_40;
  
                    /* 0x161d630  489  format_timestamp */
  uStack_40 = _DAT_101fb7140 ^ (ulonglong)auStack_b8;
  if ((param_4 & 1) == 0) {
    cVar1 = qlocaltime();
  }
  else {
    cVar1 = qgmtime(&uStack_68,param_3 >> 0x20);
  }
  if (cVar1 != '\0') {
    puStack_88 = &UNK_10198fc08;
    if ((param_4 & 2) != 0) {
      puStack_88 = &UNK_101d05e40;
    }
    uStack_70 = uStack_68;
    iStack_98 = iStack_58 + 1;
    uStack_78 = uStack_64;
    uStack_80 = uStack_60;
    uStack_90 = uStack_5c;
    iVar2 = qsnprintf(param_1,param_2,&UNK_101d653b0,iStack_54 + 0x76c);
    puVar3 = (undefined2 *)(param_1 + iVar2);
    uVar4 = param_2 - iVar2;
    if ((param_4 & 4) != 0) {
      iVar2 = qsnprintf(puVar3,uVar4,&UNK_101d653d0,(param_3 & 0xffffffff) / 1000);
      puVar3 = (undefined2 *)((longlong)puVar3 + (longlong)iVar2);
      uVar4 = uVar4 - (longlong)iVar2;
    }
    if ((((param_4 & 2) != 0) && ((param_4 & 1) != 0)) && (1 < uVar4)) {
      *puVar3 = 0x5a;
    }
  }
  FUN_1015efaf0(uStack_40 ^ (ulonglong)auStack_b8);
  return;
}

