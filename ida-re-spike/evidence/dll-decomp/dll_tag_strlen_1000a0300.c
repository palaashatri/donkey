// requested: tag_strlen
// resolved: tag_strlen @ 1000a0300


longlong tag_strlen(byte *param_1)

{
  byte bVar1;
  int iVar2;
  ulonglong uVar3;
  longlong lVar4;
  byte *apbStackX_8 [4];
  
                    /* 0xa0300  1766  tag_strlen */
  if (param_1 == (byte *)0x0) {
    return -1;
  }
  lVar4 = 0;
  apbStackX_8[0] = param_1;
  do {
    while( true ) {
      while (bVar1 = *apbStackX_8[0], 0x7f < bVar1) {
        iVar2 = get_utf8_char(apbStackX_8);
        if (iVar2 == -1) {
          apbStackX_8[0] = apbStackX_8[0] + 1;
        }
        lVar4 = lVar4 + 1;
      }
      if (bVar1 == 0) {
        return lVar4;
      }
      if (bVar1 == 1) break;
      if (bVar1 == 2) {
        uVar3 = 0;
        do {
          if (*apbStackX_8[0] == 0) {
            return lVar4;
          }
          uVar3 = uVar3 + 1;
          apbStackX_8[0] = apbStackX_8[0] + 1;
        } while (uVar3 < 2);
        if (uVar3 != 2) {
          return lVar4;
        }
      }
      else if (bVar1 == 3) {
        uVar3 = 0;
        do {
          if (*apbStackX_8[0] == 0) {
            return lVar4;
          }
          uVar3 = uVar3 + 1;
          apbStackX_8[0] = apbStackX_8[0] + 1;
        } while (uVar3 < 2);
        if (uVar3 != 2) {
          return lVar4;
        }
        lVar4 = lVar4 + 1;
      }
      else {
        apbStackX_8[0] = apbStackX_8[0] + 1;
        if (bVar1 != 4) {
          lVar4 = lVar4 + 1;
        }
      }
    }
    if (apbStackX_8[0][1] == 0x28) {
      uVar3 = 0;
      do {
        if (*apbStackX_8[0] == 0) {
          return lVar4;
        }
        if (apbStackX_8[0][1] == 0) {
          uVar3 = uVar3 + 1;
          apbStackX_8[0] = apbStackX_8[0] + 1;
          break;
        }
        if (apbStackX_8[0][2] == 0) {
          uVar3 = uVar3 + 2;
          apbStackX_8[0] = apbStackX_8[0] + 2;
          break;
        }
        if (apbStackX_8[0][3] == 0) {
          uVar3 = uVar3 + 3;
          apbStackX_8[0] = apbStackX_8[0] + 3;
          break;
        }
        apbStackX_8[0] = apbStackX_8[0] + 4;
        uVar3 = uVar3 + 4;
      } while (uVar3 < 0x10);
      if (uVar3 != 0x10) {
        return lVar4;
      }
    }
    uVar3 = 0;
    do {
      if (*apbStackX_8[0] == 0) {
        return lVar4;
      }
      uVar3 = uVar3 + 1;
      apbStackX_8[0] = apbStackX_8[0] + 1;
    } while (uVar3 < 2);
    if (uVar3 != 2) {
      return lVar4;
    }
  } while( true );
}

