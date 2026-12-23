// requested: get_dtype_flag
// resolved: get_dtype_flag @ 1000be080


undefined8 get_dtype_flag(undefined1 param_1)

{
  int iVar1;
  longlong lVar2;
  undefined8 uVar3;
  
                    /* 0xbe080  575  get_dtype_flag */
  switch(param_1) {
  case 1:
    return 0x10000400;
  case 2:
    return 0x20000400;
  case 3:
    return 0x80000400;
  case 4:
    goto code_r0x0001000be125;
  case 5:
    return 0x40000400;
  case 6:
    return 0xa0000400;
  case 7:
    return 0x30000400;
  case 8:
    return 0x70000400;
  default:
    return 0x400;
  case 0xf:
    lVar2 = get_ph();
    iVar1 = FUN_1000bd4e0(lVar2);
    if (iVar1 != 8) {
      uVar3 = 0x400;
      if ((longlong)iVar1 == *(longlong *)(lVar2 + 0x78)) {
        uVar3 = 0x40000400;
      }
      return uVar3;
    }
code_r0x0001000be125:
    return 0x90000400;
  case 0x10:
    return 0xe0000400;
  }
}

