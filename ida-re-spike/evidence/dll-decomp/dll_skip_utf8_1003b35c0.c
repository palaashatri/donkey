// requested: skip_utf8
// resolved: skip_utf8 @ 1003b35c0


longlong skip_utf8(longlong *param_1,longlong param_2)

{
  byte bVar1;
  byte bVar2;
  byte *pbVar3;
  byte *pbVar4;
  uint uVar5;
  uint uVar6;
  byte *pbVar7;
  
                    /* 0x3b35c0  1740  skip_utf8 */
  pbVar4 = (byte *)*param_1;
  if (param_2 == 0) {
    *param_1 = (longlong)pbVar4;
    return 0;
  }
  do {
    bVar1 = *pbVar4;
    pbVar3 = pbVar4 + 1;
    if (bVar1 == 0) {
      *param_1 = (longlong)pbVar4;
      return param_2;
    }
    uVar5 = 0xffffffff;
    if (bVar1 < 0x80) {
      pbVar7 = pbVar3;
      uVar5 = (uint)bVar1;
      goto code_r0x0001003b3717;
    }
    pbVar7 = pbVar4;
    if ((bVar1 & 0xe0) == 0xc0) {
      if ((byte)(*pbVar3 + 0x80) < 0x40) {
        uVar6 = (bVar1 & 0x1f) << 6 | *pbVar3 & 0x3f;
        uVar5 = 0xffffffff;
        if (0x7f < uVar6) {
          uVar5 = uVar6;
        }
        pbVar7 = pbVar4 + 2;
        if (uVar5 == 0xffffffff) {
          pbVar7 = pbVar4;
        }
      }
    }
    else if ((bVar1 & 0xf0) == 0xe0) {
      if ((byte)(*pbVar3 + 0x80) < 0x40) {
        if ((byte)(pbVar4[2] + 0x80) < 0x40) {
          uVar6 = ((bVar1 & 0xf) << 6 | *pbVar3 & 0x3f) << 6 | pbVar4[2] & 0x3f;
          uVar5 = 0xffffffff;
          if (0x7ff < uVar6) {
            uVar5 = uVar6;
          }
          pbVar7 = pbVar4 + 3;
          if (uVar5 == 0xffffffff) {
            pbVar7 = pbVar4;
          }
        }
      }
    }
    else if ((bVar1 & 0xf8) == 0xf0) {
      bVar2 = *pbVar3;
      if (((byte)(bVar2 + 0x80) < 0x40) && ((byte)(pbVar4[2] + 0x80) < 0x40)) {
        pbVar3 = pbVar4 + 4;
        if ((byte)(pbVar4[3] + 0x80) < 0x40) {
          uVar6 = (((bVar1 & 7) << 6 | bVar2 & 0x3f) << 6 | pbVar4[2] & 0x3f) << 6 |
                  pbVar4[3] & 0x3f;
          uVar5 = 0xffffffff;
          if (uVar6 - 0x10000 < 0x100000) {
            uVar5 = uVar6;
          }
          goto code_r0x0001003b3717;
        }
      }
    }
    else {
code_r0x0001003b3717:
      pbVar4 = pbVar3;
      if (uVar5 == 0xffffffff) {
        pbVar4 = pbVar7;
      }
      pbVar7 = pbVar4;
      if (uVar5 == 0) break;
    }
    pbVar4 = pbVar7 + 1;
    if (uVar5 != 0xffffffff) {
      pbVar4 = pbVar7;
    }
    param_2 = param_2 + -1;
  } while (param_2 != 0);
  *param_1 = (longlong)pbVar4;
  return param_2;
}

