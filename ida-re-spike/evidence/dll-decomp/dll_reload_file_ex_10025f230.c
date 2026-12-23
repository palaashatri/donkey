// requested: reload_file_ex
// resolved: reload_file_ex @ 10025f230


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void reload_file_ex(longlong param_1,undefined1 param_2,undefined2 param_3)

{
  longlong *plVar1;
  char cVar2;
  int iVar3;
  undefined8 uVar4;
  longlong lVar5;
  undefined *puVar6;
  undefined1 auStack_608 [40];
  undefined *puStack_5e0;
  longlong lStack_5d8;
  longlong alStack_5c8 [10];
  undefined8 uStack_578;
  longlong lStack_570;
  longlong lStack_568;
  undefined8 uStack_560;
  undefined8 uStack_558;
  undefined1 auStack_550 [260];
  char cStack_44c;
  char acStack_448 [1024];
  ulonglong uStack_48;
  
                    /* 0x25f230  1553  reload_file_ex */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x680);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_608;
  if (param_1 == 0) {
    iVar3 = getinf(5);
    if (iVar3 != 2) {
      alStack_5c8[0] = 0;
      uStack_578 = 0;
      lStack_570 = 0;
      lStack_568 = 0;
      uStack_560 = 0;
      uStack_558 = 0;
      cStack_44c = '\x01';
      auStack_550[0] = 0;
      FUN_10025c850(auStack_550,0x104);
      cVar2 = FUN_100259690(alStack_5c8,auStack_550);
      if ((cVar2 == '\0') || (lStack_570 != 0)) {
        if ((cStack_44c != '\0') && (alStack_5c8[0] != 0)) {
          if ((debug & 0x10) != 0) {
            FUN_10004bc80(&UNK_1019b21d0,auStack_550);
          }
          free_dll(alStack_5c8);
        }
        if (lStack_568 != 0) {
          uStack_560 = 0;
          func_0x0001003afc60(lStack_568);
          lStack_568 = 0;
          uStack_558 = 0;
        }
        if (lStack_570 != 0) {
          *(int *)(lStack_570 + 0xc) = *(int *)(lStack_570 + 0xc) + -1;
        }
      }
      else {
        if ((cStack_44c != '\0') && (alStack_5c8[0] != 0)) {
          if ((debug & 0x10) != 0) {
            FUN_10004bc80(&UNK_1019b21d0,auStack_550);
          }
          free_dll(alStack_5c8);
        }
        if (lStack_568 != 0) {
          uStack_560 = 0;
          func_0x0001003afc60(lStack_568);
          lStack_568 = 0;
          uStack_558 = 0;
        }
        if (lStack_570 != 0) {
          *(int *)(lStack_570 + 0xc) = *(int *)(lStack_570 + 0xc) + -1;
        }
      }
    }
  }
  else {
    iVar3 = getinf(5,param_1,param_2);
    if (iVar3 == 2) {
      uVar4 = open_linput(param_1,param_2);
      FUN_10025c100(plVar1,uVar4);
      close_linput(uVar4);
    }
    else {
      FUN_10025c850(acStack_448,0x400);
      FUN_10025c7d0(&puStack_5e0);
      if ((acStack_448[0] != '\0') && (lVar5 = open_linput(param_1,param_2), lVar5 != 0)) {
        *(undefined2 *)(*(longlong *)(*plVar1 + 0x668) + 0x910) = param_3;
        if ((*(ushort *)(*(longlong *)(*plVar1 + 0x668) + 0x910) & 0x200) != 0) {
          *(undefined1 *)((longlong)plVar1 + 9) = 1;
        }
        puVar6 = &UNK_10198c24b;
        if (lStack_5d8 != 0) {
          puVar6 = puStack_5e0;
        }
        FUN_10025aa00(plVar1,lVar5,acStack_448,puVar6);
        *(undefined1 *)((longlong)plVar1 + 9) = 0;
        close_linput(lVar5);
      }
      if (puStack_5e0 != (undefined *)0x0) {
        lStack_5d8 = 0;
        func_0x0001003afc60();
      }
    }
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_608);
  return;
}

