// requested: pipe_process
// resolved: pipe_process @ 1003d12d0


longlong pipe_process(longlong *param_1,longlong *param_2,longlong param_3,undefined8 param_4)

{
  code *pcVar1;
  int iVar2;
  longlong lVar3;
  undefined *puVar4;
  longlong lStack_68;
  longlong lStack_60;
  longlong lStack_58;
  longlong lStack_50;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  undefined4 auStack_30 [2];
  undefined8 uStack_28;
  undefined4 uStack_20;
  
                    /* 0x3d12d0  1294  pipe_process */
  lStack_58 = 0;
  lStack_68 = 0;
  lStack_50 = 0;
  lStack_60 = 0;
  if (param_2 != (longlong *)0x0) {
    auStack_30[0] = 0x18;
    uStack_20 = 1;
    uStack_28 = 0;
    iVar2 = CreatePipe(&lStack_58,&lStack_50,auStack_30,0);
    if ((iVar2 == 0) && (iVar2 = GetLastError(), iVar2 != 0)) {
      if (under_debugger == '\0') {
        interr(0xc6d);
        pcVar1 = (code *)swi(3);
        lVar3 = (*pcVar1)();
        return lVar3;
      }
      pcVar1 = (code *)swi(3);
      lVar3 = (*pcVar1)();
      return lVar3;
    }
    *param_2 = lStack_50;
  }
  if (param_1 != (longlong *)0x0) {
    auStack_30[0] = 0x18;
    uStack_20 = 1;
    uStack_28 = 0;
    iVar2 = CreatePipe(&lStack_68,&lStack_60,auStack_30,0);
    if ((iVar2 == 0) && (iVar2 = GetLastError(), iVar2 != 0)) {
      if (under_debugger == '\0') {
        interr(0xc6e);
        pcVar1 = (code *)swi(3);
        lVar3 = (*pcVar1)();
        return lVar3;
      }
      pcVar1 = (code *)swi(3);
      lVar3 = (*pcVar1)();
      return lVar3;
    }
    *param_1 = lStack_68;
  }
  if (((lStack_50 != 0) && (iVar2 = SetHandleInformation(lStack_50,1,0), iVar2 == 0)) ||
     ((lStack_68 != 0 && (iVar2 = SetHandleInformation(lStack_68,1,0), iVar2 == 0)))) {
    if (under_debugger == '\0') {
      interr(0xc6f);
      pcVar1 = (code *)swi(3);
      lVar3 = (*pcVar1)();
      return lVar3;
    }
    pcVar1 = (code *)swi(3);
    lVar3 = (*pcVar1)();
    return lVar3;
  }
  *(longlong *)(param_3 + 0x20) = lStack_58;
  *(longlong *)(param_3 + 0x28) = lStack_60;
  puStack_48 = (undefined *)0x0;
  lStack_40 = 0;
  uStack_38 = 0;
  lVar3 = launch_process(param_3,&puStack_48);
  if ((lStack_58 != 0) && (iVar2 = CloseHandle(), iVar2 == 0)) {
    GetLastError();
  }
  if ((lStack_60 != 0) && (iVar2 = CloseHandle(), iVar2 == 0)) {
    GetLastError();
  }
  if (lVar3 == 0) {
    puVar4 = &UNK_10198c24b;
    if (lStack_40 != 0) {
      puVar4 = puStack_48;
    }
    FUN_10002cc20(param_4,&UNK_101990938,*(undefined8 *)(param_3 + 0x10),puVar4);
    if ((param_1 != (longlong *)0x0) && (iVar2 = CloseHandle(*param_1), iVar2 == 0)) {
      GetLastError();
    }
    if ((param_2 != (longlong *)0x0) && (iVar2 = CloseHandle(*param_2), iVar2 == 0)) {
      GetLastError();
    }
    if (puStack_48 != (undefined *)0x0) {
      lStack_40 = 0;
      func_0x0001003afc60();
    }
    lVar3 = 0;
  }
  else if (puStack_48 != (undefined *)0x0) {
    lStack_40 = 0;
    func_0x0001003afc60();
  }
  return lVar3;
}

