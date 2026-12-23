// requested: set_dbg_pointer
// resolved: set_dbg_pointer @ 1000c0bf0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_dbg_pointer(undefined8 param_1)

{
  char cVar1;
  
                    /* 0xc0bf0  1614  set_dbg_pointer */
  cVar1 = func_0x00010009ef90();
  if (cVar1 != '\0') {
    *(undefined8 *)(lRam0000000101fddb40 + 0x250) = param_1;
  }
  _dbg = param_1;
  return;
}

