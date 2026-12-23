// requested: is_debugger_on
// resolved: is_debugger_on @ 1000c0b80


undefined8 is_debugger_on(void)

{
                    /* 0xc0b80  992  is_debugger_on */
  return CONCAT71((int7)((ulonglong)lRam0000000101fddb40 >> 8),
                  *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x288) != 0);
}

