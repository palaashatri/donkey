// requested: reg_finder_can_resolve_mem
// resolved: reg_finder_can_resolve_mem @ 101603fe0


undefined1 reg_finder_can_resolve_mem(longlong *param_1,undefined8 param_2)

{
  char cVar1;
  
                    /* 0x1603fe0  1517  reg_finder_can_resolve_mem */
  cVar1 = FUN_1015fbe10(param_2);
  if (cVar1 == '\0') {
    cVar1 = (**(code **)(*param_1 + 0x20))(param_1,param_2);
    if (cVar1 == '\0') {
      return 0;
    }
  }
  return 1;
}

