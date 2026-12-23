// requested: put_utf8_char
// resolved: put_utf8_char @ 1003b32a0


longlong put_utf8_char(byte *param_1,uint param_2)

{
  byte *pbVar1;
  
                    /* 0x3b32a0  1332  put_utf8_char */
  pbVar1 = param_1;
  if (0x7f < param_2) {
    if (param_2 < 0x800) {
      *param_1 = (byte)(param_2 >> 6) & 0x1f | 0xc0;
      pbVar1 = param_1 + 1;
    }
    else if (param_2 < 0x10000) {
      *param_1 = (byte)(param_2 >> 0xc) & 0xf | 0xe0;
      param_1[1] = (byte)(param_2 >> 6) & 0x3f | 0x80;
      pbVar1 = param_1 + 2;
    }
    else {
      if (0x10ffff < param_2) {
        *param_1 = 0;
        return -1;
      }
      *param_1 = (byte)(param_2 >> 0x12) & 7 | 0xf0;
      param_1[1] = (byte)(param_2 >> 0xc) & 0x3f | 0x80;
      param_1[2] = (byte)(param_2 >> 6) & 0x3f | 0x80;
      pbVar1 = param_1 + 3;
    }
    param_2 = (uint)((byte)param_2 & 0x3f | 0x80);
  }
  *pbVar1 = (byte)param_2;
  pbVar1[1] = 0;
  return (longlong)(pbVar1 + 1) - (longlong)param_1;
}

