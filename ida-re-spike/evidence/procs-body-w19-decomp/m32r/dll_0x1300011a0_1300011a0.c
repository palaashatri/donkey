// requested: 0x1300011a0
// resolved: FUN_1300011a0 @ 1300011a0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_1300011a0(longlong param_1,longlong param_2)

{
  undefined8 uVar1;
  ushort uVar2;
  short sVar3;
  code *pcVar4;
  undefined8 uVar5;
  undefined8 uVar6;
  undefined8 uVar7;
  undefined8 uVar8;
  undefined1 uVar9;
  ushort uVar10;
  ushort uVar11;
  undefined2 uVar12;
  short sVar13;
  int iVar14;
  ushort *puVar15;
  undefined2 uVar16;
  uint uVar17;
  short *psVar18;
  uint uVar19;
  longlong lVar20;
  ulonglong uVar21;
  byte bVar22;
  undefined1 auStack_1f8 [32];
  uint uStack_1d8;
  int iStack_1c8;
  undefined1 auStack_1b8 [26];
  short sStack_19e;
  ulonglong uStack_48;
  
  uStack_48 = _DAT_13000c0c0 ^ (ulonglong)auStack_1f8;
  sVar13 = 0;
  uVar10 = func_0x000130004ef4(param_2);
  uVar19 = (uint)uVar10;
  if ((0x7fff < uVar10) && ((*(byte *)(param_2 + 0x10) & 3) != 0)) {
    uVar19 = uVar10 & 0x7fff;
  }
  uVar10 = (ushort)(uVar19 >> 8);
  if ((uVar19 & 0xf0f0) == 0xd000) {
    uVar11 = func_0x000130004ef4(param_2);
    uVar2 = *(ushort *)(&UNK_1300080a0 + (ulonglong)(uVar11 & 0xf0 | (uint)(uVar11 >> 0xc)) * 2);
    *(ushort *)(param_2 + 0x18) = uVar2;
    if (uVar2 != 0) {
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(ushort *)(param_2 + 0x56) = uVar10 & 0xf;
      *(ushort *)(param_2 + 0x2e) = uVar11 >> 8 & 0xf;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined1 *)(param_2 + 0x51) = 1;
      *(undefined1 *)(param_2 + 0x55) = 1;
      lVar20 = *(longlong *)(param_1 + 0x10);
      if (((*(int *)(lVar20 + 0x68) <= (int)(uint)uVar2) &&
          ((int)(uint)uVar2 < *(int *)(lVar20 + 0x6c))) &&
         ((*(uint *)(*(longlong *)(lVar20 + 0x70) + 8 +
                    (longlong)(int)((uint)uVar2 - *(int *)(lVar20 + 0x68)) * 0x10) & 0x400) != 0)) {
        *(undefined1 *)(param_2 + 0x79) = 1;
        *(ushort *)(param_2 + 0x7e) = (ushort)uVar19 & 0xf;
        *(undefined1 *)(param_2 + 0x7d) = 1;
      }
    }
    goto DAT_130001666;
  }
  if ((uVar19 & 0xfffff000) == 0x5000) {
    uVar17 = uVar19 >> 5 & 7;
    if (uVar17 == 0) {
      *(undefined2 *)(param_2 + 0x18) = 0x4b;
    }
    else if (uVar17 == 1) {
      *(undefined2 *)(param_2 + 0x18) = 0x48;
    }
    else {
      if (uVar17 != 2) goto code_r0x000130001335;
      *(undefined2 *)(param_2 + 0x18) = 0x45;
    }
    *(ulonglong *)(param_2 + 0x58) = (ulonglong)(uVar19 & 0x1f);
    *(undefined1 *)(param_2 + 0x29) = 1;
    *(ushort *)(param_2 + 0x2e) = uVar10 & 0xf;
    *(undefined1 *)(param_2 + 0x51) = 5;
    goto code_r0x0001300016ff;
  }
code_r0x000130001335:
  if (*(int *)(param_1 + 0xec) == 1) {
    if ((uVar19 & 0xf0) == 0x90) {
      uVar12 = 0x6a;
    }
    else {
      if ((uVar19 & 0xf0) != 0x80) goto code_r0x000130001443;
      uVar12 = 0x6b;
    }
    uVar17 = uVar19 & 0xff0f;
    if (uVar17 == 0x5004) {
      *(undefined2 *)(param_2 + 0x2e) = 0x16;
      *(undefined2 *)(param_2 + 0x56) = 0x17;
code_r0x000130001426:
      *(undefined1 *)(param_2 + 0x55) = 1;
      *(undefined1 *)(param_2 + 0x51) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined2 *)(param_2 + 0x18) = uVar12;
    }
    else {
      if (uVar17 == 0x5005) {
        *(undefined2 *)(param_2 + 0x2e) = 0x16;
        *(undefined2 *)(param_2 + 0x56) = 0x17;
      }
      else {
        if (uVar17 == 0x5400) {
          *(undefined2 *)(param_2 + 0x2e) = 0x17;
          *(undefined1 *)(param_2 + 0x2d) = 1;
          *(undefined1 *)(param_2 + 0x29) = 1;
          *(undefined2 *)(param_2 + 0x18) = uVar12;
          goto DAT_130001666;
        }
        if (uVar17 != 0x5401) {
          if (uVar17 != 0x5404) goto code_r0x000130001443;
          *(undefined2 *)(param_2 + 0x2e) = 0x17;
          *(undefined2 *)(param_2 + 0x56) = 0x17;
          goto code_r0x000130001426;
        }
        *(undefined2 *)(param_2 + 0x2e) = 0x17;
        *(undefined2 *)(param_2 + 0x56) = 0x16;
      }
      *(undefined1 *)(param_2 + 0x51) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined1 *)(param_2 + 0x55) = 1;
      *(undefined1 *)(param_2 + 0x79) = 5;
      *(undefined8 *)(param_2 + 0x80) = 2;
      *(undefined1 *)(param_2 + 0x7d) = 0;
      *(undefined2 *)(param_2 + 0x18) = uVar12;
    }
    goto DAT_130001666;
  }
code_r0x000130001443:
  puVar15 = (ushort *)FUN_130001910(param_1,uVar19);
  if (puVar15 == (ushort *)0x0) goto DAT_130001666;
  uVar21 = (ulonglong)*puVar15;
  *(ushort *)(param_2 + 0x18) = *puVar15;
  iVar14 = func_0x000130001840(puVar15);
  iStack_1c8 = iVar14;
  if (iVar14 == 0x10) {
    uVar17 = 0;
    psVar18 = (short *)&UNK_1300082a2;
    do {
      if (psVar18[-1] == (short)uVar21) {
        sVar13 = func_0x000130004eee(*(longlong *)(param_2 + 0x10) + 2);
        if (sVar13 == *psVar18) {
          sVar13 = func_0x000130004ef4(param_2);
          iVar14 = 0x20;
          goto code_r0x000130001511;
        }
        sVar3 = *(short *)(param_2 + 0x18);
        if (sVar3 == 0x19) {
          uVar10 = 0x5a;
          uVar21 = 0x5a;
        }
        else {
          if (sVar3 == 0x6e) {
            uVar10 = 0x6c;
          }
          else {
            if (sVar3 != 0x6c) goto DAT_130001666;
            uVar10 = 0x6d;
          }
          uVar21 = (ulonglong)uVar10;
        }
        *(ushort *)(param_2 + 0x18) = uVar10;
      }
      uVar17 = uVar17 + 1;
      psVar18 = psVar18 + 2;
    } while (uVar17 < 8);
    iVar14 = iStack_1c8;
  }
  else {
    if (iVar14 != 0x20) {
      if (*under_debugger_exref == (code)0x0) {
        func_0x000130004ee8(0x27dc);
        pcVar4 = (code *)swi(3);
        (*pcVar4)();
        return;
      }
      pcVar4 = (code *)swi(3);
      (*pcVar4)();
      return;
    }
    sVar13 = func_0x000130004ef4(param_2);
  }
code_r0x000130001511:
  if (*(uint *)(puVar15 + 6) != 0) {
    uStack_1d8 = *(uint *)(puVar15 + 6);
    FUN_130001a60(param_2,uVar19,sVar13,param_2 + 0x28);
  }
  if (*(uint *)(puVar15 + 8) != 0) {
    uStack_1d8 = *(uint *)(puVar15 + 8);
    FUN_130001a60(param_2,uVar19,sVar13,param_2 + 0x50);
  }
  uVar17 = *(uint *)(puVar15 + 10);
  if (uVar17 != 0) {
    lVar20 = param_2 + 0x50;
    if ((uVar17 >> 0x14 & 1) == 0) {
      lVar20 = param_2 + 0x78;
    }
    uStack_1d8 = uVar17;
    FUN_130001a60(param_2,uVar19,sVar13,lVar20);
  }
  switch(*(undefined4 *)puVar15) {
  case 9:
  case 0xe:
  case 0x11:
  case 0x14:
  case 0x21:
    bVar22 = 0x20;
    if (iVar14 == 0x10) {
      bVar22 = 0x10;
    }
    *(byte *)(param_2 + 0x20) = *(byte *)(param_2 + 0x20) | bVar22;
    break;
  case 0x1d:
    if ((*(char *)(param_2 + 0x70) == '\x01') && (*(short *)(param_2 + 0x56) == 0xf)) {
      uVar12 = 0x1d;
      uVar16 = 0x3c;
code_r0x0001300016d6:
      if ((*(byte *)(param_1 + 0xe8) & 1) != 0) {
        uVar12 = uVar16;
      }
      *(undefined2 *)(param_2 + 0x18) = uVar12;
      uVar9 = 3;
      if ((*(byte *)(param_1 + 0xe8) & 1) != 0) {
        uVar9 = 0;
      }
      *(undefined1 *)(param_2 + 0x51) = uVar9;
    }
    break;
  case 0x32:
    goto code_r0x0001300015ef;
  case 0x35:
    uVar5 = *(undefined8 *)(param_2 + 0x28);
    uVar6 = *(undefined8 *)(param_2 + 0x30);
    uVar7 = *(undefined8 *)(param_2 + 0x38);
    uVar8 = *(undefined8 *)(param_2 + 0x40);
    uVar1 = *(undefined8 *)(param_2 + 0x48);
    *(undefined8 *)(param_2 + 0x28) = *(undefined8 *)(param_2 + 0x50);
    *(undefined8 *)(param_2 + 0x30) = *(undefined8 *)(param_2 + 0x58);
    *(undefined8 *)(param_2 + 0x38) = *(undefined8 *)(param_2 + 0x60);
    *(undefined8 *)(param_2 + 0x40) = *(undefined8 *)(param_2 + 0x68);
    *(undefined8 *)(param_2 + 0x48) = *(undefined8 *)(param_2 + 0x70);
    *(undefined8 *)(param_2 + 0x50) = uVar5;
    *(undefined8 *)(param_2 + 0x58) = uVar6;
    *(undefined8 *)(param_2 + 0x60) = uVar7;
    *(undefined8 *)(param_2 + 0x68) = uVar8;
    *(undefined8 *)(param_2 + 0x70) = uVar1;
code_r0x0001300015ef:
    switch(*(undefined2 *)(param_2 + 0x56)) {
    case 0:
      *(undefined2 *)(param_2 + 0x56) = 0x10;
      break;
    case 1:
      *(undefined2 *)(param_2 + 0x56) = 0x11;
      break;
    case 2:
      *(undefined2 *)(param_2 + 0x56) = 0x12;
      break;
    case 3:
      *(undefined2 *)(param_2 + 0x56) = 0x13;
      break;
    default:
      *(undefined2 *)(param_2 + 0x56) = 0xffff;
      goto DAT_130001666;
    case 6:
      *(undefined2 *)(param_2 + 0x56) = 0x14;
      break;
    case 7:
      *(undefined2 *)(param_2 + 0x56) = 0x1a;
    }
    break;
  case 0x4c:
    if ((*(char *)(param_2 + 0x70) == '\x03') && (*(short *)(param_2 + 0x56) == 0xf)) {
      uVar12 = 0x4c;
      uVar16 = 0x3b;
      goto code_r0x0001300016d6;
    }
    break;
  case 0x5d:
  case 0x5e:
  case 0x5f:
  case 0x60:
  case 0x61:
  case 0x62:
  case 99:
  case 100:
  case 0x65:
  case 0x66:
  case 0x67:
  case 0x68:
  case 0x69:
    *(undefined1 *)(param_2 + 0x79) = 1;
    *(undefined2 *)(param_2 + 0x7e) = 0x17;
    *(undefined1 *)(param_2 + 0x7d) = 2;
  }
  if (iVar14 == 0x10) {
code_r0x0001300016ff:
    if (((*(ulonglong *)(param_2 + 0x10) & 3) == 0) &&
       (sVar13 = func_0x000130004eee((ulonglong)*(ushort *)(param_2 + 0x1a) +
                                     *(ulonglong *)(param_2 + 0x10)), sVar13 < 0)) {
      if (sVar13 == -0x1000) {
        *(short *)(param_2 + 0x1a) = *(short *)(param_2 + 0x1a) + 2;
        *(byte *)(param_2 + 0x20) = *(byte *)(param_2 + 0x20) | 1;
      }
      else if (uVar19 == 0x7000) {
        FUN_1300011a0(param_1,param_2);
        *(byte *)(param_2 + 0x20) = *(byte *)(param_2 + 0x20) | 2;
      }
      else {
        func_0x000130001000(auStack_1b8);
        func_0x000130004efa(auStack_1b8,
                            (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10));
        if (sStack_19e == 2) {
          *(byte *)(param_2 + 0x20) = *(byte *)(param_2 + 0x20) | 4;
        }
      }
    }
  }
DAT_130001666:
  FUN_130005120(uStack_48 ^ (ulonglong)auStack_1f8);
  return;
}

