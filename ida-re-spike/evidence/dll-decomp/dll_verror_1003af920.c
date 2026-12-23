// requested: verror
// resolved: verror @ 1003af920


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void verror(longlong param_1,undefined8 param_2)

{
  code *pcVar1;
  undefined8 uVar2;
  
                    /* 0x3af920  1873  verror */
  if (param_1 != 0) {
    if (_callui == (code *)0x0) {
      qveprintf();
      uVar2 = __acrt_iob_func(2);
      qfputc(10,uVar2);
    }
    else {
      (*_callui)(0x18,3,param_1,param_2);
    }
  }
  _errorexit = _errorexit + 1;
  qexit(1);
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

