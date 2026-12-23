// requested: get_dtype_size
// resolved: get_dtype_size @ 1000be190


ulonglong get_dtype_size(undefined1 param_1)

{
  char cVar1;
  byte bVar2;
  longlong lVar3;
  
                    /* 0xbe190  576  get_dtype_size */
  switch(param_1) {
  case 0:
    return 1;
  case 1:
  case 0x12:
    return 2;
  case 2:
  case 3:
    return 4;
  case 4:
  case 7:
    return 8;
  case 5:
  case 6:
    lVar3 = get_ph();
    return *(ulonglong *)(lVar3 + 0x78);
  case 8:
    return 0x10;
  default:
    return 0;
  case 0xb:
    return 6;
  case 0xf:
    break;
  case 0x10:
    return 0x20;
  case 0x11:
    return 0x40;
  }
  lVar3 = get_ph();
  cVar1 = getinf(0x42);
  if (cVar1 == '\0') {
    return *(ulonglong *)(lVar3 + 0x78);
  }
  bVar2 = getinf(0x42);
  return (ulonglong)bVar2;
}

