// requested: get_utf8_char
// resolved: get_utf8_char @ 1003b2f10


uint get_utf8_char(longlong *param_1)

{
  byte *pbVar1;
  byte bVar2;
  byte *pbVar3;
  uint uVar4;
  uint uVar5;
  
                    /* 0x3b2f10  834  get_utf8_char */
  pbVar3 = (byte *)*param_1;
  bVar2 = *pbVar3;
  pbVar1 = pbVar3 + 1;
  if (bVar2 == 0) {
    return 0;
  }
  uVar4 = 0xffffffff;
  if (bVar2 < 0x80) {
    *param_1 = (longlong)pbVar1;
    *param_1 = (longlong)pbVar1;
    return (uint)bVar2;
  }
  if ((bVar2 & 0xe0) == 0xc0) {
    if (((byte)(*pbVar1 + 0x80) < 0x40) &&
       (uVar5 = (bVar2 & 0x1f) << 6 | *pbVar1 & 0x3f, 0x7f < uVar5)) {
      *param_1 = (longlong)(pbVar3 + 2);
      return uVar5;
    }
  }
  else if ((bVar2 & 0xf0) == 0xe0) {
    if ((byte)(*pbVar1 + 0x80) < 0x40) {
      if (((byte)(pbVar3[2] + 0x80) < 0x40) &&
         (uVar5 = ((bVar2 & 0xf) << 6 | *pbVar1 & 0x3f) << 6 | pbVar3[2] & 0x3f, 0x7ff < uVar5)) {
        *param_1 = (longlong)(pbVar3 + 3);
        return uVar5;
      }
    }
  }
  else if ((((bVar2 & 0xf8) == 0xf0) && ((byte)(*pbVar1 + 0x80) < 0x40)) &&
          ((byte)(pbVar3[2] + 0x80) < 0x40)) {
    if (((byte)(pbVar3[3] + 0x80) < 0x40) &&
       (uVar5 = (((bVar2 & 7) << 6 | *pbVar1 & 0x3f) << 6 | pbVar3[2] & 0x3f) << 6 |
                pbVar3[3] & 0x3f, uVar5 - 0x10000 < 0x100000)) {
      *param_1 = (longlong)(pbVar3 + 4);
      uVar4 = uVar5;
    }
  }
  return uVar4;
}

