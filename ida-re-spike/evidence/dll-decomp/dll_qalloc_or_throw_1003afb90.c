// requested: qalloc_or_throw
// resolved: qalloc_or_throw @ 1003afb90


void qalloc_or_throw(longlong param_1)

{
  code *pcVar1;
  undefined4 *puVar2;
  longlong lVar3;
  
                    /* 0x3afb90  1336  qalloc_or_throw */
  if (param_1 != 0) {
    if (param_1 < 1) {
      puVar2 = (undefined4 *)_errno();
      *puVar2 = 0xc;
    }
    else {
      lVar3 = malloc();
      if (lVar3 != 0) {
        return;
      }
    }
    func_0x0001003b4090(1);
  }
  FUN_1003afb20();
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

