// requested: read2bytes
// resolved: read2bytes @ 10193f8c0


undefined8 read2bytes(undefined8 param_1,ushort *param_2,char param_3)

{
  int iVar1;
  
                    /* 0x193f8c0  1492  read2bytes */
  iVar1 = qread(param_1,param_2,2);
  if (iVar1 != 2) {
    return 0xffffffff;
  }
  if (param_3 != '\0') {
    *param_2 = *param_2 >> 8 | *param_2 << 8;
  }
  return 0;
}

