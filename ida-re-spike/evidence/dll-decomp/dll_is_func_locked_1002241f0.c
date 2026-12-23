// requested: is_func_locked
// resolved: is_func_locked @ 1002241f0


bool is_func_locked(undefined8 param_1)

{
  int iVar1;
  
                    /* 0x2241f0  999  is_func_locked */
  iVar1 = FUN_10013adc0(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
  return 0 < iVar1;
}

