// requested: qrealloc_or_throw
// resolved: qrealloc_or_throw @ 1003afcd0


void qrealloc_or_throw(undefined8 param_1,ulonglong param_2)

{
  code *pcVar1;
  undefined4 *puVar2;
  longlong lVar3;
  
                    /* 0x3afcd0  1410  qrealloc_or_throw */
  if (param_2 < 0x7fffffffffffffff) {
    if (param_2 == 0) {
      free();
    }
    else {
      if ((longlong)param_2 < 1) {
        puVar2 = (undefined4 *)_errno();
        *puVar2 = 0xc;
      }
      else {
        lVar3 = realloc();
        if (lVar3 != 0) {
          return;
        }
      }
      func_0x0001003b4090(1);
    }
  }
  FUN_1003afb20();
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

