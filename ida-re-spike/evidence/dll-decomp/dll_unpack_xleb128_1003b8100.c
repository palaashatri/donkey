// requested: unpack_xleb128
// resolved: unpack_xleb128 @ 1003b8100


ulonglong unpack_xleb128(ulonglong *param_1,int param_2,char param_3,undefined8 *param_4,
                        byte *param_5)

{
  byte bVar1;
  code *pcVar2;
  uint uVar3;
  ulonglong in_RAX;
  undefined7 uVar4;
  ulonglong uVar5;
  int iVar6;
  byte *pbVar7;
  int iVar8;
  
                    /* 0x3b8100  1828  unpack_xleb128 */
  pbVar7 = (byte *)*param_4;
  uVar5 = 0;
  iVar8 = 0;
  iVar6 = param_2;
  do {
    if (param_5 <= pbVar7) break;
    bVar1 = *pbVar7;
    pbVar7 = pbVar7 + 1;
    if (iVar6 < 7) {
      uVar3 = 0xff << ((byte)iVar6 & 0x1f);
      in_RAX = (ulonglong)uVar3;
      if ((param_3 != '\0') && (-1 < (char)bVar1)) {
        in_RAX = (ulonglong)(uVar3 & 0xffffffbf);
      }
      if (((byte)in_RAX & bVar1 & 0x7f) != 0) break;
    }
    in_RAX = (ulonglong)(bVar1 & 0x7f) << ((byte)iVar8 & 0x3f);
    iVar8 = iVar8 + 7;
    uVar5 = uVar5 | in_RAX;
    iVar6 = iVar6 + -7;
    if (-1 < (char)bVar1) {
      if (param_1 != (ulonglong *)0x0) {
        if ((param_3 != '\0') && ((bVar1 & 0x40) != 0)) {
          in_RAX = -1L << ((byte)iVar8 & 0x3f);
          uVar5 = uVar5 | in_RAX;
        }
        if (param_2 != 0x10) {
          uVar4 = (undefined7)(in_RAX >> 8);
          if (param_2 == 0x20) {
            *(int *)param_1 = (int)uVar5;
            *param_4 = pbVar7;
            return CONCAT71(uVar4,1);
          }
          if (param_2 == 0x40) {
            *param_1 = uVar5;
            *param_4 = pbVar7;
            return CONCAT71(uVar4,1);
          }
          if (under_debugger == '\0') {
            interr(0x4a3);
            pcVar2 = (code *)swi(3);
            uVar5 = (*pcVar2)();
            return uVar5;
          }
          pcVar2 = (code *)swi(3);
          uVar5 = (*pcVar2)();
          return uVar5;
        }
        *(short *)param_1 = (short)uVar5;
      }
      *param_4 = pbVar7;
      return CONCAT71((int7)(in_RAX >> 8),1);
    }
  } while (iVar8 < param_2);
  return in_RAX & 0xffffffffffffff00;
}

