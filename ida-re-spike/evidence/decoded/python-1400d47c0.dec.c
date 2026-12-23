// keyword: python  string: 0x1403adde0
// function: 1400d47c0
// decoded function: FUN_1400d47c0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

ulonglong FUN_1400d47c0(void)

{
  char cVar1;
  int iVar2;
  code *pcVar3;
  ulonglong uVar4;
  undefined **ppuVar5;
  undefined1 auStack_478 [32];
  undefined **ppuStack_458;
  undefined **ppuStack_448;
  ulonglong uStack_440;
  ulonglong uStack_438;
  undefined **ppuStack_430;
  longlong lStack_428;
  undefined8 uStack_420;
  undefined1 auStack_418 [1024];
  ulonglong uStack_18;
  
  uStack_18 = DAT_140616640 ^ (ulonglong)auStack_478;
  pcVar3 = dbg_exref;
  if ((((*(longlong *)dbg_exref == 0) || (DAT_1406397f4 != 0)) ||
      ((*(byte *)(*(longlong *)dbg_exref + 0x20) & 0x80) != 0)) ||
     (pcVar3 = (code *)is_trusted_idb(), (char)pcVar3 != '\0')) {
    uVar4 = (ulonglong)pcVar3 & 0xffffffffffffff00;
  }
  else {
    ppuStack_430 = (undefined **)0x0;
    lStack_428 = 0;
    uStack_420 = 0;
    ppuStack_448 = (undefined **)0x0;
    uStack_440 = 0;
    uStack_438 = 0;
    auStack_418[0] = 0;
    DAT_14062459c = 0;
    FUN_1400d4080(auStack_418,0x400);
    FUN_1400dadd0(&ppuStack_430,"Parameters");
    if ((((*(byte *)(*(longlong *)dbg_exref + 0x20) & 1) == 0) ||
        ((cVar1 = FUN_1400dadd0(&ppuStack_448,&DAT_1403b039c), cVar1 == '\0' &&
         (cVar1 = reg_str_get(&ppuStack_448,"DefaultRemoteHost64",0), cVar1 == '\0')))) ||
       (uStack_440 < 2)) {
      if (uStack_438 < 0x13) {
        ppuStack_448 = (undefined **)qvector_reserve(&ppuStack_448,ppuStack_448,0x13,1);
      }
      uStack_440 = 0x13;
      memmove(ppuStack_448,"the local computer",0x12);
      *(undefined1 *)((longlong)ppuStack_448 + 0x12) = 0;
    }
    ppuStack_458 = &PTR_14038bf10;
    if (uStack_440 != 0) {
      ppuStack_458 = ppuStack_448;
    }
    ppuVar5 = &PTR_14038bf10;
    if (lStack_428 != 0) {
      ppuVar5 = ppuStack_430;
    }
    iVar2 = FUN_140025640(0,
                          "TITLE Debugger warning\nICON WARNING\nAUTOHIDE NONE\nHIDECANCEL\nPLEASE READ CAREFULLY - RISK OF UNAUTHORIZED CODE EXECUTION!\n\nYou are about to launch the following application under debugger:\n\n%s %s\non %s\n\nDebugging a program means that its code will be executed on your system.\nAlso, idc/python code in the breakpoint/event/trace conditions will run.\nWatch expressions and other locations may contain idc/python code too.\nBe especially careful if you received the input file and/or the idb file\nfrom a third party!\n\nAre you sure you want to continue?\n\nNOTE: see also the MAX_TRUSTED_IDB_COUNT parameter in ida.cfg for more info.\n"
                          ,auStack_418,ppuVar5);
    if (ppuStack_448 != (undefined **)0x0) {
      uStack_440 = 0;
      qfree();
      ppuStack_448 = (undefined **)0x0;
      uStack_438 = 0;
    }
    if (ppuStack_430 != (undefined **)0x0) {
      lStack_428 = 0;
      qfree();
    }
    uVar4 = (ulonglong)(iVar2 != 1);
  }
  return uVar4;
}

