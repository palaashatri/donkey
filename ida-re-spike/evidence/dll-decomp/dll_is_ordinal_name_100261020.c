// requested: is_ordinal_name
// resolved: is_ordinal_name @ 100261020


ulonglong is_ordinal_name(char *param_1,uint *param_2)

{
  char cVar1;
  uint uVar2;
  ulonglong in_RAX;
  uint uVar3;
  
                    /* 0x261020  1017  is_ordinal_name */
  if ((param_1 != (char *)0x0) && (*param_1 == '#')) {
    uVar3 = 0;
    while( true ) {
      param_1 = param_1 + 1;
      cVar1 = *param_1;
      uVar2 = (uint)cVar1;
      in_RAX = (ulonglong)uVar2;
      if (cVar1 == '\0') break;
      if (-1 < cVar1) {
        if (param_2 != (uint *)0x0) {
          *param_2 = uVar2 & 0x3f | uVar3 << 6;
        }
        return CONCAT71((uint7)(uint3)(uVar2 >> 8),1);
      }
      uVar3 = uVar2 & 0x7f | uVar3 * 0x80;
    }
  }
  return in_RAX & 0xffffffffffffff00;
}

