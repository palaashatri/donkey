// requested: invalidate_dbgmem_config
// resolved: invalidate_dbgmem_config @ 1000c0a80


void invalidate_dbgmem_config(void)

{
  longlong lVar1;
  
                    /* 0xc0a80  968  invalidate_dbgmem_config */
  lVar1 = lRam0000000101fddb40;
  *(undefined1 *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x2a5) = 0;
  *(undefined8 *)(*(longlong *)(lVar1 + 0x668) + 800) = 0xffffffffffffffff;
  return;
}

