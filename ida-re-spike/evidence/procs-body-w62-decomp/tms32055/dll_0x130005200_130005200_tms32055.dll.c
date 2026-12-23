// requested: 0x130005200
// resolved: FUN_130005200 @ 130005200


undefined1 FUN_130005200(longlong param_1)

{
  char cVar1;
  
  cVar1 = *(char *)(param_1 + 1);
  if ((((cVar1 == '\x01') || (cVar1 == '\x05')) || (cVar1 == '\n')) || (cVar1 == '\v')) {
    return 1;
  }
  return 0;
}

