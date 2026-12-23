// requested: free_idcv
// resolved: free_idcv @ 100345fe0


void free_idcv(char *param_1)

{
  code *pcVar1;
  
                    /* 0x345fe0  494  free_idcv */
  if (param_1 == (char *)0x0) {
    if (under_debugger == '\0') {
      interr(0xa60);
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  if (*param_1 == '\x05') {
    FUN_1003409b0(*(undefined8 *)(param_1 + 8),param_1);
  }
  else if (*param_1 == '\a') {
    if (*(longlong *)(param_1 + 8) != 0) {
      param_1[0x10] = '\0';
      param_1[0x11] = '\0';
      param_1[0x12] = '\0';
      param_1[0x13] = '\0';
      param_1[0x14] = '\0';
      param_1[0x15] = '\0';
      param_1[0x16] = '\0';
      param_1[0x17] = '\0';
      func_0x0001003afc60();
      param_1[0x18] = '\0';
      param_1[0x19] = '\0';
      param_1[0x1a] = '\0';
      param_1[0x1b] = '\0';
      param_1[0x1c] = '\0';
      param_1[0x1d] = '\0';
      param_1[0x1e] = '\0';
      param_1[0x1f] = '\0';
    }
    *param_1 = '\x02';
    param_1[8] = '\0';
    param_1[9] = '\0';
    param_1[10] = '\0';
    param_1[0xb] = '\0';
    param_1[0xc] = '\0';
    param_1[0xd] = '\0';
    param_1[0xe] = '\0';
    param_1[0xf] = '\0';
    return;
  }
  *param_1 = '\x02';
  param_1[8] = '\0';
  param_1[9] = '\0';
  param_1[10] = '\0';
  param_1[0xb] = '\0';
  param_1[0xc] = '\0';
  param_1[0xd] = '\0';
  param_1[0xe] = '\0';
  param_1[0xf] = '\0';
  return;
}

