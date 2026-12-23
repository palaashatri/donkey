// requested: is_debugger_memory
// resolved: is_debugger_memory @ 1000c0b00


undefined8 is_debugger_memory(undefined8 param_1)

{
  longlong *plVar1;
  longlong lVar2;
  
                    /* 0xc0b00  991  is_debugger_memory */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if ((((int)plVar1[0x54] < 1) && (plVar1[0x51] != 0)) &&
     ((*(uint *)(*(longlong *)(*plVar1 + 0x250) + 0x20) >> 0x15 & 1) == 0)) {
    FUN_1000c0820(plVar1,0);
    lVar2 = rangeset_t_find_range(plVar1 + 0x56,param_1);
    if (lVar2 != 0) {
      return 1;
    }
  }
  return 0;
}

