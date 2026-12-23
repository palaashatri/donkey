// FUN_130004c50 @ 130004c50


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

ulonglong FUN_130004c50(undefined8 *param_1)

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
  undefined8 uVar13;
  undefined8 *puVar14;
  undefined8 *puVar15;
  ulonglong uVar16;
  undefined8 *puVar17;
  longlong lVar18;
  undefined8 *puVar19;
  uint uVar20;
  undefined1 auStack_318 [32];
  undefined8 local_2f8 [3];
  short sStack_2e0;
  short sStack_2ca;
  char cStack_2a7;
  ushort uStack_2a2;
  longlong lStack_2a0;
  short sStack_27a;
  undefined8 local_188 [2];
  longlong local_178;
  ulonglong uStack_170;
  longlong local_158;
  ushort uStack_132;
  ulonglong local_18;
  
  uVar16 = DAT_1300130c0 ^ (ulonglong)auStack_318;
  if (param_1[3] == -1) {
    local_18 = uVar16;
    FUN_130001000(local_188);
    decode_insn(local_188,*param_1);
    lVar18 = 2;
    puVar14 = local_188;
    puVar15 = local_2f8;
    do {
      puVar19 = puVar15;
      puVar17 = puVar14;
      uVar1 = puVar17[1];
      uVar10 = puVar17[2];
      uVar11 = puVar17[3];
      *puVar19 = *puVar17;
      puVar19[1] = uVar1;
      uVar1 = puVar17[4];
      uVar12 = puVar17[5];
      puVar19[2] = uVar10;
      puVar19[3] = uVar11;
      uVar10 = puVar17[6];
      uVar11 = puVar17[7];
      puVar19[4] = uVar1;
      puVar19[5] = uVar12;
      uVar1 = puVar17[8];
      uVar12 = puVar17[9];
      puVar19[6] = uVar10;
      puVar19[7] = uVar11;
      uVar10 = puVar17[10];
      uVar11 = puVar17[0xb];
      puVar19[8] = uVar1;
      puVar19[9] = uVar12;
      uVar1 = puVar17[0xc];
      uVar12 = puVar17[0xd];
      puVar19[10] = uVar10;
      puVar19[0xb] = uVar11;
      uVar10 = puVar17[0xe];
      uVar11 = puVar17[0xf];
      puVar19[0xc] = uVar1;
      puVar19[0xd] = uVar12;
      puVar19[0xe] = uVar10;
      puVar19[0xf] = uVar11;
      lVar18 = lVar18 + -1;
      puVar14 = puVar17 + 0x10;
      puVar15 = puVar19 + 0x10;
    } while (lVar18 != 0);
    uVar10 = puVar17[0x11];
    uVar1 = puVar17[0x1c];
    uVar20 = 0xffffffff;
    uVar11 = puVar17[0x12];
    uVar12 = puVar17[0x13];
    lVar18 = -1;
    puVar19[0x10] = puVar17[0x10];
    puVar19[0x11] = uVar10;
    uVar10 = puVar17[0x14];
    uVar13 = puVar17[0x15];
    puVar19[0x12] = uVar11;
    puVar19[0x13] = uVar12;
    uVar11 = puVar17[0x16];
    uVar12 = puVar17[0x17];
    puVar19[0x14] = uVar10;
    puVar19[0x15] = uVar13;
    uVar2 = *(undefined4 *)(puVar17 + 0x18);
    uVar3 = *(undefined4 *)((longlong)puVar17 + 0xc4);
    uVar4 = *(undefined4 *)(puVar17 + 0x19);
    uVar5 = *(undefined4 *)((longlong)puVar17 + 0xcc);
    puVar19[0x16] = uVar11;
    puVar19[0x17] = uVar12;
    uVar6 = *(undefined4 *)(puVar17 + 0x1a);
    uVar7 = *(undefined4 *)((longlong)puVar17 + 0xd4);
    uVar8 = *(undefined4 *)(puVar17 + 0x1b);
    uVar9 = *(undefined4 *)((longlong)puVar17 + 0xdc);
    *(undefined4 *)(puVar19 + 0x18) = uVar2;
    *(undefined4 *)((longlong)puVar19 + 0xc4) = uVar3;
    *(undefined4 *)(puVar19 + 0x19) = uVar4;
    *(undefined4 *)((longlong)puVar19 + 0xcc) = uVar5;
    *(undefined4 *)(puVar19 + 0x1a) = uVar6;
    *(undefined4 *)((longlong)puVar19 + 0xd4) = uVar7;
    *(undefined4 *)(puVar19 + 0x1b) = uVar8;
    *(undefined4 *)((longlong)puVar19 + 0xdc) = uVar9;
    puVar19[0x1c] = uVar1;
    uVar16 = uStack_170;
    if ((short)uStack_170 == 0xa3) {
      uVar20 = (uint)uStack_132;
      lVar18 = -local_158;
      uVar16 = decode_insn(local_2f8,(uStack_170 >> 0x10 & 0xffff) + local_178);
    }
    if (((sStack_2e0 == 0x65) && (sStack_2ca == 0xe)) && (sStack_27a == 0xe)) {
      uVar16 = 0;
      if (cStack_2a7 == '\x01') {
        uVar16 = (ulonglong)uStack_2a2;
        if (uStack_2a2 != uVar20) goto LAB_130004daf;
      }
      else {
        if ((cStack_2a7 != '\x05') || (uVar20 != 0xffffffff)) goto LAB_130004daf;
        lVar18 = -lStack_2a0;
      }
      if (0 < lVar18) {
        param_1[2] = param_1[2] | 0x10;
        uVar16 = add_frame(param_1,lVar18,0,0);
        return uVar16;
      }
    }
  }
LAB_130004daf:
  return uVar16 & 0xffffffffffffff00;
}

