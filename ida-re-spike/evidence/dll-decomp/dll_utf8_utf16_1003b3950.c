// requested: utf8_utf16
// resolved: utf8_utf16 @ 1003b3950


undefined8 utf8_utf16(longlong *param_1,longlong param_2,int param_3)

{
  ulonglong uVar1;
  uint uVar2;
  longlong lVar3;
  longlong lVar4;
  ulonglong uVar5;
  int iVar6;
  longlong lStackX_10;
  
                    /* 0x3b3950  1847  utf8_utf16 */
  iVar6 = 0x10;
  if (0 < param_3) {
    iVar6 = param_3;
  }
  lStackX_10 = param_2;
  if ((ulonglong)param_1[2] < (ulonglong)(longlong)iVar6) {
    lVar3 = qvector_reserve(param_1,*param_1,(longlong)iVar6,2);
    *param_1 = lVar3;
  }
  iVar6 = 0;
  do {
    while( true ) {
      if ((-1 < param_3) && (param_3 <= iVar6)) {
        return 1;
      }
      uVar2 = get_utf8_char(&lStackX_10);
      if (uVar2 != 0) break;
      if (param_3 < 0) {
        return 1;
      }
      lVar4 = param_1[1];
      lStackX_10 = lStackX_10 + 1;
      uVar5 = param_1[2];
      lVar3 = lVar4 + -1;
code_r0x0001003b3a05:
      if (lVar4 == 0) {
        lVar3 = 0;
      }
      uVar1 = lVar3 + 2;
      if (uVar5 < uVar1) {
        lVar4 = qvector_reserve(param_1,*param_1,uVar1,2);
        *param_1 = lVar4;
      }
      param_1[1] = uVar1;
      iVar6 = iVar6 + 1;
      *(short *)(*param_1 + lVar3 * 2) = (short)uVar2;
      *(undefined2 *)(*param_1 + 2 + lVar3 * 2) = 0;
    }
    if (uVar2 == 0xffffffff) {
      return 0;
    }
    lVar4 = param_1[1];
    uVar5 = param_1[2];
    lVar3 = lVar4 + -1;
    if (uVar2 < 0x10000) goto code_r0x0001003b3a05;
    if (lVar4 == 0) {
      lVar3 = 0;
    }
    uVar1 = lVar3 + 2;
    if (uVar5 < uVar1) {
      lVar4 = qvector_reserve(param_1,*param_1,uVar1,2);
      *param_1 = lVar4;
    }
    param_1[1] = uVar1;
    *(ushort *)(*param_1 + lVar3 * 2) = (ushort)(uVar2 - 0x10000 >> 10) & 0x3ff | 0xd800;
    *(undefined2 *)(*param_1 + 2 + lVar3 * 2) = 0;
    uVar5 = param_1[1];
    lVar3 = uVar5 - 1;
    if (uVar5 == 0) {
      lVar3 = 0;
    }
    uVar5 = lVar3 + 2;
    if ((ulonglong)param_1[2] < uVar5) {
      lVar4 = qvector_reserve(param_1,*param_1,uVar5,2);
      *param_1 = lVar4;
    }
    param_1[1] = uVar5;
    iVar6 = iVar6 + 1;
    *(ushort *)(*param_1 + lVar3 * 2) = (ushort)(uVar2 - 0x10000) & 0x3ff | 0xdc00;
    *(undefined2 *)(*param_1 + 2 + lVar3 * 2) = 0;
  } while( true );
}

