// requested: is_dbgmem_valid
// resolved: is_dbgmem_valid @ 1000c0ad0


longlong is_dbgmem_valid(void)

{
  uint7 uVar1;
  
                    /* 0xc0ad0  990  is_dbgmem_valid */
  uVar1 = (uint7)((ulonglong)lRam0000000101fddb40 >> 8);
  if ((*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x288) == 0) ||
     (*(char *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x2a5) != '\0')) {
    return CONCAT71(uVar1,1);
  }
  return (ulonglong)uVar1 << 8;
}

