// requested: unlock_dbgmem_config
// resolved: unlock_dbgmem_config @ 1000c0c40


void unlock_dbgmem_config(void)

{
  int iVar1;
  
                    /* 0xc0c40  1820  unlock_dbgmem_config */
  iVar1 = *(int *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x2a0);
  if (0 < iVar1) {
    *(int *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x2a0) = iVar1 + -1;
  }
  return;
}

