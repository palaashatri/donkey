// requested: is_valid_utf8
// resolved: is_valid_utf8 @ 1003b3080


undefined8 is_valid_utf8(byte *param_1)

{
  byte bVar1;
  byte *pbVar2;
  uint uVar3;
  uint uVar4;
  
                    /* 0x3b3080  1037  is_valid_utf8 */
  bVar1 = *param_1;
  do {
    if (bVar1 == 0) {
      return 1;
    }
    uVar3 = (uint)bVar1;
    pbVar2 = param_1 + 1;
    uVar4 = 0xffffffff;
    if (bVar1 < 0x80) {
      uVar4 = uVar3;
    }
    else if ((bVar1 & 0xe0) == 0xc0) {
      bVar1 = *pbVar2;
      pbVar2 = param_1 + 2;
      if (0x3f < (byte)(bVar1 + 0x80)) {
        return 0;
      }
      uVar3 = (uVar3 & 0x1f) << 6 | bVar1 & 0x3f;
      if (0x7f < uVar3) {
        uVar4 = uVar3;
      }
    }
    else if ((bVar1 & 0xf0) == 0xe0) {
      bVar1 = *pbVar2;
      if (0x3f < (byte)(bVar1 + 0x80)) {
        return 0;
      }
      pbVar2 = param_1 + 3;
      if (0x3f < (byte)(param_1[2] + 0x80)) {
        return 0;
      }
      uVar3 = ((uVar3 & 0xf) << 6 | bVar1 & 0x3f) << 6 | param_1[2] & 0x3f;
      if (0x7ff < uVar3) {
        uVar4 = uVar3;
      }
    }
    else if ((bVar1 & 0xf8) == 0xf0) {
      bVar1 = *pbVar2;
      if (0x3f < (byte)(bVar1 + 0x80)) {
        return 0;
      }
      if (0x3f < (byte)(param_1[2] + 0x80)) {
        return 0;
      }
      pbVar2 = param_1 + 4;
      if (0x3f < (byte)(param_1[3] + 0x80)) {
        return 0;
      }
      uVar3 = (((uVar3 & 7) << 6 | bVar1 & 0x3f) << 6 | param_1[2] & 0x3f) << 6 | param_1[3] & 0x3f;
      uVar4 = 0xffffffff;
      if (uVar3 - 0x10000 < 0x100000) {
        uVar4 = uVar3;
      }
    }
    if (uVar4 == 0xffffffff) {
      return 0;
    }
    bVar1 = *pbVar2;
    param_1 = pbVar2;
  } while( true );
}

