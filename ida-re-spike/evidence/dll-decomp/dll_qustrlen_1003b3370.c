// requested: qustrlen
// resolved: qustrlen @ 1003b3370


longlong qustrlen(byte *param_1)

{
  byte bVar1;
  byte *pbVar2;
  uint uVar3;
  longlong lVar4;
  uint uVar5;
  byte *pbVar6;
  
                    /* 0x3b3370  1460  qustrlen */
  bVar1 = *param_1;
  lVar4 = 0;
  do {
    if (bVar1 == 0) {
      return lVar4;
    }
    uVar3 = (uint)bVar1;
    pbVar2 = param_1 + 1;
    uVar5 = 0xffffffff;
    if (bVar1 < 0x80) {
      pbVar6 = pbVar2;
      uVar5 = uVar3;
code_r0x0001003b34a4:
      param_1 = pbVar2;
      if (uVar5 == 0xffffffff) {
        param_1 = pbVar6;
      }
    }
    else {
      pbVar6 = param_1;
      if ((bVar1 & 0xe0) == 0xc0) {
        bVar1 = *pbVar2;
        pbVar2 = param_1 + 2;
        if ((byte)(bVar1 + 0x80) < 0x40) {
          uVar3 = (uVar3 & 0x1f) << 6 | bVar1 & 0x3f;
          if (0x7f < uVar3) {
code_r0x0001003b34a1:
            uVar5 = uVar3;
          }
          goto code_r0x0001003b34a4;
        }
      }
      else if ((bVar1 & 0xf0) == 0xe0) {
        bVar1 = *pbVar2;
        if ((byte)(bVar1 + 0x80) < 0x40) {
          pbVar2 = param_1 + 3;
          if ((byte)(param_1[2] + 0x80) < 0x40) {
            uVar3 = ((uVar3 & 0xf) << 6 | bVar1 & 0x3f) << 6 | param_1[2] & 0x3f;
            if (0x7ff < uVar3) goto code_r0x0001003b34a1;
            goto code_r0x0001003b34a4;
          }
        }
      }
      else {
        if ((bVar1 & 0xf8) != 0xf0) goto code_r0x0001003b34a4;
        bVar1 = *pbVar2;
        if (((byte)(bVar1 + 0x80) < 0x40) && ((byte)(param_1[2] + 0x80) < 0x40)) {
          pbVar2 = param_1 + 4;
          if ((byte)(param_1[3] + 0x80) < 0x40) {
            uVar3 = (((uVar3 & 7) << 6 | bVar1 & 0x3f) << 6 | param_1[2] & 0x3f) << 6 |
                    param_1[3] & 0x3f;
            if (uVar3 - 0x10000 < 0x100000) goto code_r0x0001003b34a1;
            goto code_r0x0001003b34a4;
          }
        }
      }
    }
    pbVar2 = param_1 + 1;
    if (uVar5 != 0xffffffff) {
      pbVar2 = param_1;
    }
    lVar4 = lVar4 + 1;
    bVar1 = *pbVar2;
    param_1 = pbVar2;
  } while( true );
}

