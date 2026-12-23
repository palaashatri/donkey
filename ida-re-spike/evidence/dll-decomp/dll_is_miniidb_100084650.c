// requested: is_miniidb
// resolved: is_miniidb @ 100084650


ulonglong is_miniidb(void)

{
  longlong lVar1;
  undefined8 *puVar2;
  
                    /* 0x84650  1011  is_miniidb */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  puVar2 = (undefined8 *)netnode_inited();
  if ((char)puVar2 != '\0') {
    puVar2 = (undefined8 *)FUN_10013a830(lVar1 + 0x538);
    while( true ) {
      if (puVar2 == (undefined8 *)0x0) {
        return 1;
      }
      if ((*(byte *)((longlong)puVar2 + 0x2c) & 8) == 0) break;
      puVar2 = (undefined8 *)FUN_10013b240(lVar1 + 0x538,*puVar2);
    }
  }
  return (ulonglong)puVar2 & 0xffffffffffffff00;
}

