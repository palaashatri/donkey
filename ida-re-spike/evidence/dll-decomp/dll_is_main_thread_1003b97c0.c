// requested: is_main_thread
// resolved: is_main_thread @ 1003b97c0


bool is_main_thread(void)

{
  undefined8 *puVar1;
  undefined4 uVar2;
  int iVar3;
  undefined8 uVar4;
  
                    /* 0x3b97c0  1007  is_main_thread */
  if (puRam0000000101fe6558 == (undefined8 *)0x0) {
    puVar1 = (undefined8 *)FUN_1015ef998(0x10);
    uVar2 = GetCurrentThreadId();
    *puVar1 = 0xffffffffffffffff;
    *(undefined4 *)(puVar1 + 1) = uVar2;
    puRam0000000101fe6558 = puVar1;
    uVar4 = FUN_1015ef998(0x28);
    InitializeCriticalSection(uVar4);
    uRam0000000101fe6550 = uVar4;
    if (puRam0000000101fe6558 == (undefined8 *)0x0) {
      return false;
    }
  }
  puVar1 = puRam0000000101fe6558;
  iVar3 = GetCurrentThreadId();
  return *(int *)(puVar1 + 1) == iVar3;
}

