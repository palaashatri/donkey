// requested: utf16_utf8
// resolved: utf16_utf8 @ 1003b3770


undefined8 utf16_utf8(undefined8 *param_1,ushort *param_2,int param_3)

{
  byte bVar1;
  int iVar2;
  undefined8 uVar3;
  uint uVar4;
  ushort uVar5;
  ushort uVar6;
  uint uVar7;
  int iVar8;
  
                    /* 0x3b3770  1846  utf16_utf8 */
  if ((param_2 == (ushort *)0x0) || (param_1 == (undefined8 *)0x0)) {
    return 0;
  }
  iVar8 = 0;
  param_1[1] = 0;
  iVar2 = 0x10;
  if (0 < param_3) {
    iVar2 = param_3;
  }
  if ((ulonglong)param_1[2] < (ulonglong)(longlong)iVar2) {
    uVar3 = qvector_reserve(param_1,*param_1,(longlong)iVar2,1);
    *param_1 = uVar3;
  }
code_r0x0001003b37e0:
  do {
    if ((-1 < param_3) && (param_3 <= iVar8)) {
      return 1;
    }
    uVar6 = *param_2;
    if ((param_3 < 0) && (uVar6 == 0)) {
      return 1;
    }
    if (0x7f < uVar6) {
      bVar1 = (byte)(uVar6 >> 8);
      if (uVar6 < 0x800) {
        uVar5 = CONCAT11(bVar1 >> 6,(char)(uVar6 >> 6)) & 0xff1f | 0xc0;
      }
      else {
        if (uVar6 - 0xd800 < 0x400) {
          if ((-1 < param_3) && (param_3 <= iVar8 + 1)) {
            return 0;
          }
          uVar5 = param_2[1];
          param_2 = param_2 + 2;
          if ((param_3 < 0) && (uVar5 == 0)) {
            return 0;
          }
          if (0x3ff < uVar5 - 0xdc00) {
            return 0;
          }
          uVar4 = uVar5 & 0x3ff;
          uVar7 = (uVar6 & 0x3ff) + 0x40;
          FUN_10002e830(param_1,uVar7 >> 8 | 0xf0);
          FUN_10002e830(param_1,uVar7 >> 2 & 0x3f | 0x80);
          FUN_10002e830(param_1,(uVar7 * 0x400 | uVar4) >> 6 & 0x3f | 0x80);
          FUN_10002e830(param_1,(byte)uVar4 & 0x3f | 0x80);
          iVar8 = iVar8 + 2;
          goto code_r0x0001003b37e0;
        }
        if (uVar6 - 0xdc00 < 0x400) {
          return 0;
        }
        FUN_10002e830(param_1,bVar1 >> 4 | 0xe0);
        uVar5 = CONCAT11(bVar1 >> 6,(char)(uVar6 >> 6)) & 0xff3f | 0x80;
      }
      FUN_10002e830(param_1,uVar5);
      uVar6 = (ushort)((byte)uVar6 & 0x3f | 0x80);
    }
    FUN_10002e830(param_1,uVar6 & 0xff);
    iVar8 = iVar8 + 1;
    param_2 = param_2 + 1;
  } while( true );
}

