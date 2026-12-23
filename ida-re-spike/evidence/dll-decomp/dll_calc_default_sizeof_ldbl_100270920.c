// requested: calc_default_sizeof_ldbl
// resolved: calc_default_sizeof_ldbl @ 100270920


undefined8 calc_default_sizeof_ldbl(byte param_1)

{
  char cVar1;
  int iVar2;
  longlong lVar3;
  
                    /* 0x270920  127  calc_default_sizeof_ldbl */
  lVar3 = get_ph();
  if (*(int *)(lVar3 + 4) == 0) {
    param_1 = param_1 & 0xf;
    if (param_1 != 1) {
      if (param_1 == 2) {
        return 10;
      }
      if (param_1 == 6) {
        iVar2 = getinf(5);
        if ((iVar2 == 0x19) || (cVar1 = getinf_flag(3,4), cVar1 != '\0')) {
          return 0x10;
        }
        return 0xc;
      }
      if (param_1 == 8) {
        return 10;
      }
    }
  }
  else if ((((*(int *)(lVar3 + 4) == 0xd) && ((param_1 & 0xf) == 6)) &&
           (iVar2 = getinf(5), iVar2 != 0x19)) && (cVar1 = getinf_flag(3,4), cVar1 != '\0')) {
    return 0x10;
  }
  return 8;
}

