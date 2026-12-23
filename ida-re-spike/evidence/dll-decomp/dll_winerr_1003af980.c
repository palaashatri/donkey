// requested: winerr
// resolved: winerr @ 1003af980


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void winerr(undefined4 param_1)

{
  ulonglong uVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  int iVar4;
  ulonglong *puVar5;
  longlong lVar6;
  undefined1 auStack_868 [32];
  undefined1 *puStack_848;
  undefined4 uStack_840;
  undefined8 uStack_838;
  undefined1 auStack_828 [2048];
  ulonglong uStack_28;
  
                    /* 0x3af980  1885  winerr */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_868;
  puVar5 = (ulonglong *)func_0x0001003b3c40();
  uStack_838 = 0;
  puStack_848 = auStack_828;
  uStack_840 = 0x400;
  iVar4 = FormatMessageW(0x1200,0,param_1,0x400);
  if (iVar4 == 0) {
    FUN_10002cc20(puVar5,&UNK_1019c6ad8,param_1);
  }
  else {
    utf16_utf8(puVar5,auStack_828,0xffffffff);
    FUN_10002c530(puVar5,&UNK_1019c6ad4,&UNK_10198fc08);
    FUN_10002c530(puVar5,&UNK_101991958,&UNK_10198fc08);
    if (1 < puVar5[1]) {
      uVar1 = *puVar5;
      uVar3 = (uVar1 - 1) + puVar5[1];
      while (uVar2 = uVar3, uVar1 < uVar2) {
        if ((*(char *)(uVar2 - 1) < '\0') ||
           (iVar4 = isspace(*(char *)(uVar2 - 1)), uVar3 = uVar2 - 1, iVar4 == 0)) break;
      }
      lVar6 = uVar2 - uVar1;
      if (lVar6 == 0) {
        if (*puVar5 != 0) {
          puVar5[1] = 0;
          qfree();
          *puVar5 = 0;
          puVar5[2] = 0;
        }
      }
      else {
        FUN_10002c830(puVar5,lVar6 + 1);
        *(undefined1 *)(lVar6 + *puVar5) = 0;
      }
    }
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_868);
  return;
}

