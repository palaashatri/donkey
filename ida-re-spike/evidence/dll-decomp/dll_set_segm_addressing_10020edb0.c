// requested: set_segm_addressing
// resolved: set_segm_addressing @ 10020edb0


undefined8 set_segm_addressing(undefined8 *param_1,ulonglong param_2)

{
  undefined8 *puVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  undefined8 uStack_18;
  undefined8 uStack_10;
  
                    /* 0x20edb0  1676  set_segm_addressing */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if ((param_1 != (undefined8 *)0x0) && (param_2 < 3)) {
    cVar2 = FUN_10020d930(puVar1,*param_1,param_1[1],
                          ~(*(ushort *)((longlong)param_1 + 0x2c) >> 2) & 2 |
                          (ushort)(*(byte *)((longlong)param_1 + 0x2b) != param_2),param_1);
    if (cVar2 != '\0') {
      lVar4 = FUN_10013b2c0(puVar1 + 0xa7,*param_1);
      if (lVar4 == 0) {
        lVar4 = FUN_10013b240(puVar1 + 0xa7,*param_1);
        if (lVar4 == 0) {
          func_0x0001003190c0(*puVar1,*(undefined1 *)((longlong)param_1 + 0x2b));
        }
      }
      *(char *)((longlong)param_1 + 0x2b) = (char)param_2;
      cVar2 = func_0x00010004c1e0(param_1);
      if (cVar2 != '\0') {
        if ((*(byte *)((longlong)param_1 + 0x2c) & 8) == 0) {
          iVar3 = getinf(4);
          setinf(4,iVar3 + 1);
        }
        uStack_18 = 0xffffffffffffffff;
        uStack_10 = 0xffffffffffffffff;
        func_0x00010027f690(puVar1,&uStack_18,1);
        return 1;
      }
    }
  }
  return 0;
}

