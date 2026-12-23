// requested: 0x130004ee0
// resolved: FUN_130004ee0 @ 130004ee0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

longlong FUN_130004ee0(undefined8 *param_1)

{
  undefined8 uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  undefined8 uVar10;
  undefined8 uVar11;
  undefined8 uVar12;
  undefined8 *puVar13;
  undefined8 *puVar14;
  undefined8 *puVar15;
  longlong lVar16;
  uint uVar17;
  undefined1 auStack_1a8 [32];
  undefined8 local_188 [2];
  longlong local_178;
  ulonglong uStack_170;
  short sStack_15a;
  longlong local_158;
  char cStack_137;
  ushort uStack_132;
  longlong lStack_130;
  short sStack_10a;
  ulonglong local_18;
  
  local_18 = DAT_1300130c0 ^ (ulonglong)auStack_1a8;
  lVar16 = 2;
  puVar13 = local_188;
  do {
    puVar15 = param_1;
    puVar14 = puVar13;
    uVar1 = puVar15[1];
    uVar10 = puVar15[2];
    uVar11 = puVar15[3];
    *puVar14 = *puVar15;
    puVar14[1] = uVar1;
    uVar1 = puVar15[4];
    uVar12 = puVar15[5];
    puVar14[2] = uVar10;
    puVar14[3] = uVar11;
    uVar10 = puVar15[6];
    uVar11 = puVar15[7];
    puVar14[4] = uVar1;
    puVar14[5] = uVar12;
    uVar1 = puVar15[8];
    uVar12 = puVar15[9];
    puVar14[6] = uVar10;
    puVar14[7] = uVar11;
    uVar10 = puVar15[10];
    uVar11 = puVar15[0xb];
    puVar14[8] = uVar1;
    puVar14[9] = uVar12;
    uVar1 = puVar15[0xc];
    uVar12 = puVar15[0xd];
    puVar14[10] = uVar10;
    puVar14[0xb] = uVar11;
    uVar10 = puVar15[0xe];
    uVar11 = puVar15[0xf];
    puVar14[0xc] = uVar1;
    puVar14[0xd] = uVar12;
    puVar14[0xe] = uVar10;
    puVar14[0xf] = uVar11;
    lVar16 = lVar16 + -1;
    puVar13 = puVar14 + 0x10;
    param_1 = puVar15 + 0x10;
  } while (lVar16 != 0);
  uVar1 = puVar15[0x11];
  uVar17 = 0xffffffff;
  uVar10 = puVar15[0x12];
  uVar11 = puVar15[0x13];
  lVar16 = -1;
  puVar14[0x10] = puVar15[0x10];
  puVar14[0x11] = uVar1;
  uVar1 = puVar15[0x14];
  uVar12 = puVar15[0x15];
  puVar14[0x12] = uVar10;
  puVar14[0x13] = uVar11;
  uVar10 = puVar15[0x16];
  uVar11 = puVar15[0x17];
  puVar14[0x14] = uVar1;
  puVar14[0x15] = uVar12;
  uVar2 = *(undefined4 *)(puVar15 + 0x18);
  uVar3 = *(undefined4 *)((longlong)puVar15 + 0xc4);
  uVar4 = *(undefined4 *)(puVar15 + 0x19);
  uVar5 = *(undefined4 *)((longlong)puVar15 + 0xcc);
  puVar14[0x16] = uVar10;
  puVar14[0x17] = uVar11;
  uVar6 = *(undefined4 *)(puVar15 + 0x1a);
  uVar7 = *(undefined4 *)((longlong)puVar15 + 0xd4);
  uVar8 = *(undefined4 *)(puVar15 + 0x1b);
  uVar9 = *(undefined4 *)((longlong)puVar15 + 0xdc);
  uVar1 = puVar15[0x1c];
  *(undefined4 *)(puVar14 + 0x18) = uVar2;
  *(undefined4 *)((longlong)puVar14 + 0xc4) = uVar3;
  *(undefined4 *)(puVar14 + 0x19) = uVar4;
  *(undefined4 *)((longlong)puVar14 + 0xcc) = uVar5;
  *(undefined4 *)(puVar14 + 0x1a) = uVar6;
  *(undefined4 *)((longlong)puVar14 + 0xd4) = uVar7;
  *(undefined4 *)(puVar14 + 0x1b) = uVar8;
  *(undefined4 *)((longlong)puVar14 + 0xdc) = uVar9;
  puVar14[0x1c] = uVar1;
  if ((short)uStack_170 == 0xa3) {
    uVar17 = (uint)uStack_132;
    lVar16 = -local_158;
    decode_insn(local_188,(uStack_170 >> 0x10 & 0xffff) + local_178);
  }
  if ((((short)uStack_170 == 0x65) && (sStack_15a == 0xe)) && (sStack_10a == 0xe)) {
    if (cStack_137 == '\x01') {
      if (uStack_132 == uVar17) {
        return lVar16;
      }
      return 0;
    }
    if ((cStack_137 == '\x05') && (uVar17 == 0xffffffff)) {
      return -lStack_130;
    }
  }
  return 0;
}

