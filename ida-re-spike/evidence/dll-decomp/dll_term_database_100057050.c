// requested: term_database
// resolved: term_database @ 100057050


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void term_database(void)

{
  undefined8 uVar1;
  longlong *plVar2;
  char cVar3;
  undefined1 auStack_158 [32];
  undefined8 uStack_138;
  undefined1 auStack_128 [272];
  ulonglong uStack_18;
  
                    /* 0x57050  1768  term_database */
  uVar1 = uRam0000000101fddaa8;
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_158;
  uStack_138 = uRam0000000101fddaa8;
  qmutex_lock(uRam0000000101fddaa8);
  if (cRam0000000101fdda82 == '\0') {
    cVar3 = func_0x00010009ef90();
    plVar2 = plRam0000000101fddb40;
    if (cVar3 != '\0') {
      cRam0000000101fdda82 = 1;
      cVar3 = func_0x00010020b7e0(1);
      if (cVar3 == '\0') {
        flush_buffers();
      }
      FUN_10011a200(plVar2,0);
      cVar3 = netnode_inited();
      if (cVar3 != '\0') {
        if (*(int *)((longlong)plVar2 + 900) != -1) {
          FUN_1002b2640(plVar2);
          FUN_1000a1370(plVar2);
        }
        func_0x0001000782d0(plVar2);
        get_root_filename(auStack_128,0x104);
        _guard_check_icall(auStack_128);
        FUN_100206850(plVar2);
        *(undefined1 *)((longlong)plVar2 + 0x9e) = 0;
      }
      if (*plVar2 != 0) {
        plVar2[1] = 0;
        func_0x0001003afc60();
        *plVar2 = 0;
        plVar2[2] = 0;
      }
      (*_callui)(0x14,(longlong)(int)plVar2[0xb]);
      FUN_10037a430();
      func_0x0001001da370(plVar2);
      FUN_100130040(plVar2,0,0,0);
      FUN_10009ee30(plVar2);
      cRam0000000101fdda82 = '\0';
    }
  }
  qmutex_unlock(uVar1);
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_158);
  return;
}

