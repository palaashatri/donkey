// requested: strrpl
// resolved: strrpl @ 1003b4520


longlong strrpl(longlong param_1,int param_2,int param_3)

{
  undefined1 *puVar1;
  
                    /* 0x3b4520  1753  strrpl */
  if ((param_2 != param_3) && (param_1 != 0)) {
    for (puVar1 = (undefined1 *)func_0x0001015f0dd2(); puVar1 != (undefined1 *)0x0;
        puVar1 = (undefined1 *)func_0x0001015f0dd2(puVar1,param_2)) {
      *puVar1 = (char)param_3;
    }
  }
  return param_1;
}

