// requested: lock_dbgmem_config
// resolved: lock_dbgmem_config @ 1000c0ba0


void lock_dbgmem_config(void)

{
  int *piVar1;
  
                    /* 0xc0ba0  1094  lock_dbgmem_config */
  piVar1 = (int *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x2a0);
  *piVar1 = *piVar1 + 1;
  return;
}

