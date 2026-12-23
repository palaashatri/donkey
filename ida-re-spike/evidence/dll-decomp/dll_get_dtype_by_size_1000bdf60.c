// requested: get_dtype_by_size
// resolved: get_dtype_by_size @ 1000bdf60


undefined8 get_dtype_by_size(ulonglong param_1)

{
  char cVar1;
  longlong lVar2;
  ulonglong uVar3;
  undefined8 uVar4;
  
                    /* 0xbdf60  574  get_dtype_by_size */
  switch(param_1) {
  case 1:
    return 0;
  case 2:
    return 1;
  case 4:
    return 2;
  case 6:
    return 0xb;
  case 8:
    return 7;
  case 0x10:
    return 8;
  case 0x20:
    return 0x10;
  case 0x40:
    return 0x11;
  }
  lVar2 = get_ph();
  cVar1 = getinf(0x42);
  if (cVar1 == '\0') {
    uVar3 = *(ulonglong *)(lVar2 + 0x78);
  }
  else {
    uVar3 = getinf(0x42);
    uVar3 = uVar3 & 0xff;
  }
  uVar4 = 0;
  if (param_1 == uVar3) {
    uVar4 = 0xf;
  }
  return uVar4;
}

