// requested: qsetenv
// resolved: qsetenv @ 1003ba700


bool qsetenv(undefined8 param_1,undefined8 param_2)

{
  undefined4 uVar1;
  int iVar2;
  undefined8 *puVar3;
  longlong lVar4;
  
                    /* 0x3ba700  1422  qsetenv */
  if (puRam0000000101fe6558 == (undefined8 *)0x0) {
    puVar3 = (undefined8 *)FUN_1015ef998(0x10);
    uVar1 = GetCurrentThreadId();
    *(undefined4 *)(puVar3 + 1) = uVar1;
    *puVar3 = 0xffffffffffffffff;
    puRam0000000101fe6558 = puVar3;
    lVar4 = FUN_1015ef998(0x28);
    InitializeCriticalSection(lVar4);
    lRam0000000101fe6550 = lVar4;
  }
  lVar4 = lRam0000000101fe6550;
  if (lRam0000000101fe6550 != 0) {
    EnterCriticalSection(lRam0000000101fe6550);
  }
  iVar2 = _putenv_s(param_1,param_2);
  if (lVar4 != 0) {
    LeaveCriticalSection(lVar4);
  }
  return iVar2 == 0;
}

