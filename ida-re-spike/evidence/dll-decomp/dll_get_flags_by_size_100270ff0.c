// requested: get_flags_by_size
// resolved: get_flags_by_size @ 100270ff0


undefined4 get_flags_by_size(longlong param_1)

{
  longlong lVar1;
  undefined4 uVar2;
  
                    /* 0x270ff0  623  get_flags_by_size */
  switch(param_1) {
  case 1:
    return 0x400;
  case 2:
    return 0x10000400;
  case 4:
    return 0x20000400;
  case 8:
    return 0x30000400;
  case 0x10:
    return 0x70000400;
  case 0x20:
    return 0xe0000400;
  case 0x40:
    return 0xf0000400;
  }
  lVar1 = get_ph();
  uVar2 = 0;
  if (param_1 == *(longlong *)(lVar1 + 0x78)) {
    uVar2 = 0x40000400;
  }
  return uVar2;
}

