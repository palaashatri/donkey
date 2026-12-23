// requested: 0x130001960
// resolved: FUN_130001960 @ 130001960


undefined2 FUN_130001960(longlong param_1,longlong param_2)

{
  code *pcVar1;
  byte bVar2;
  undefined1 uVar3;
  char cVar4;
  undefined2 uVar5;
  short sVar6;
  longlong lVar7;
  ulonglong uVar8;
  int iVar9;
  ushort uVar10;
  int iVar11;
  uint uVar12;
  uint uVar13;
  
  lVar7 = get_sreg(*(undefined8 *)(param_2 + 0x10),0x26);
  if ((*(int *)(param_1 + 0xf8) == 2) && (lVar7 - 1U < 0xfffffffffffffffe)) {
    uVar5 = FUN_130001010(param_2);
    return uVar5;
  }
  bVar2 = insn_get_next_byte(param_2);
  uVar12 = (uint)bVar2;
  sVar6 = *(short *)(&DAT_130009520 + (ulonglong)bVar2 * 4);
  uVar10 = *(ushort *)(&DAT_130009522 + (ulonglong)bVar2 * 4);
  *(short *)(param_2 + 0x18) = sVar6;
  if (sVar6 == 0xc4) {
    bVar2 = insn_get_next_byte(param_2);
    uVar13 = (uint)bVar2;
    sVar6 = *(short *)(&DAT_130009920 + (longlong)(int)uVar13 * 4);
    *(short *)(param_2 + 0x18) = sVar6;
    if ((sVar6 == 0) ||
       (((*(ushort *)(&DAT_130009922 + (longlong)(int)uVar13 * 4) >> 0xd & 1) != 0 &&
        (*(int *)(param_1 + 0xf8) != 2)))) {
      *(undefined2 *)(param_2 + 0x18) = 0xc4;
      *(undefined1 *)(param_2 + 0x29) = 5;
      *(undefined1 *)(param_2 + 0x2d) = 0;
      *(ulonglong *)(param_2 + 0x30) = (ulonglong)bVar2;
      return *(undefined2 *)(param_2 + 0x1a);
    }
    uVar12 = uVar13 | 0x100;
    uVar10 = *(ushort *)(&DAT_130009922 + (longlong)(int)uVar13 * 4) & 0xdfff;
  }
  uVar3 = 0;
  switch(sVar6) {
  case 0:
    goto switchD_130001a4f_caseD_0;
  case 0x8a:
    uVar3 = 1;
    break;
  case 0xf2:
  case 0xf3:
  case 0xf4:
  case 0xf5:
  case 0xf6:
  case 0xf7:
  case 0xf8:
  case 0xf9:
  case 0xfa:
  case 0xfb:
  case 0xfc:
  case 0xfd:
    *(byte *)(param_2 + 0x48) = *(byte *)(param_2 + 0x48) | 0x40;
  }
  if (0x408 < uVar10) {
    if (uVar10 < 0x881) {
      if (uVar10 == 0x880) {
        uVar8 = FUN_130002810(param_2,param_2 + 0x28,uVar3);
        if ((char)uVar8 == '\0') {
          return 0;
        }
        uVar8 = FUN_130002810(param_2,param_2 + 0x50,uVar3);
        if ((char)uVar8 == '\0') {
          return 0;
        }
        goto LAB_1300022eb;
      }
      if (uVar10 == 0x410) {
        uVar10 = insn_get_next_word(param_2);
        FUN_130002b00(param_2,param_2 + 0x28,(uint)uVar10);
LAB_1300021d0:
        bVar2 = insn_get_next_byte(param_2);
        *(ulonglong *)(param_2 + 0x58) = (ulonglong)bVar2;
        *(undefined1 *)(param_2 + 0x51) = 5;
        *(undefined1 *)(param_2 + 0x55) = 0;
        if ((*(short *)(param_2 + 0x18) == 0x28) || (*(short *)(param_2 + 0x18) == 0x26)) {
          cVar4 = insn_get_next_byte(param_2);
          *(undefined1 *)(param_2 + 0x79) = 7;
          *(undefined1 *)(param_2 + 0x7d) = 9;
          *(ulonglong *)(param_2 + 0x88) =
               (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 8) + (longlong)cVar4
          ;
        }
        goto LAB_1300022eb;
      }
      if (uVar10 == 0x480) {
        uVar8 = FUN_130002810(param_2,param_2 + 0x28,uVar3);
        if ((char)uVar8 == '\0') {
          return 0;
        }
        if ((*(byte *)(param_2 + 0x48) & 4) != 0) {
          return 0;
        }
        goto LAB_1300021d0;
      }
      if (uVar10 == 0x802) {
        uVar8 = FUN_130002810(param_2,param_2 + 0x50,uVar3);
        if ((char)uVar8 == '\0') {
          return 0;
        }
        bVar2 = insn_get_next_byte(param_2);
        *(ulonglong *)(param_2 + 0x30) = (ulonglong)bVar2;
        *(undefined1 *)(param_2 + 0x29) = 5;
        *(undefined1 *)(param_2 + 0x2d) = 0;
        goto LAB_1300022eb;
      }
      if (uVar10 == 0x804) {
        uVar8 = FUN_130002810(param_2,param_2 + 0x50,uVar3);
        if ((char)uVar8 == '\0') {
          return 0;
        }
LAB_130002141:
        uVar10 = insn_get_next_word(param_2);
        *(undefined1 *)(param_2 + 0x29) = 5;
        *(undefined1 *)(param_2 + 0x2d) = 1;
        *(ulonglong *)(param_2 + 0x30) = (ulonglong)uVar10;
        goto LAB_1300022eb;
      }
      if (uVar10 != 0x810) goto LAB_130002414;
      uVar8 = FUN_130002810(param_2,param_2 + 0x50,uVar3);
      if ((char)uVar8 == '\0') {
        return 0;
      }
      uVar10 = insn_get_next_word(param_2);
      lVar7 = param_2 + 0x28;
    }
    else {
      if (uVar10 == 0x1002) {
        bVar2 = insn_get_next_byte(param_2);
        uVar8 = (ulonglong)bVar2;
        *(undefined1 *)(param_2 + 0x2d) = 0;
LAB_1300022c7:
        *(ulonglong *)(param_2 + 0x30) = uVar8;
        *(undefined1 *)(param_2 + 0x29) = 5;
      }
      else {
        if (uVar10 == 0x1004) {
          uVar10 = insn_get_next_word(param_2);
          uVar8 = (ulonglong)uVar10;
          *(undefined1 *)(param_2 + 0x2d) = 1;
          goto LAB_1300022c7;
        }
        if (uVar10 == 0x1010) {
          uVar10 = insn_get_next_word(param_2);
          FUN_130002b00(param_2,param_2 + 0x28,(uint)uVar10);
        }
        else {
          if (uVar10 != 0x1080) {
LAB_130002414:
            if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
              interr(0x27b3);
            }
            pcVar1 = (code *)swi(3);
            uVar5 = (*pcVar1)();
            return uVar5;
          }
          uVar8 = FUN_130002810(param_2,param_2 + 0x28,uVar3);
          if ((char)uVar8 == '\0') {
            return 0;
          }
        }
      }
      uVar10 = insn_get_next_word(param_2);
      lVar7 = param_2 + 0x50;
    }
LAB_1300022df:
    FUN_130002b00(param_2,lVar7,(uint)uVar10);
    goto LAB_1300022eb;
  }
  if (uVar10 == 0x408) {
    FUN_130002a70(param_2,param_2 + 0x28);
    goto LAB_1300021d0;
  }
  if (uVar10 < 0x21) {
    if (uVar10 == 0x20) {
      if ((uVar12 == 0x21) &&
         ((uVar8 = get_flags_ex(*(longlong *)(param_2 + 0x10) + 1,4), ((uint)uVar8 & 0x600) == 0x600
          || ((uVar8 >> 0xc & 1) != 0)))) {
        *(undefined2 *)(param_2 + 0x18) = 0xd1;
      }
      else {
        cVar4 = insn_get_next_byte(param_2);
        *(undefined1 *)(param_2 + 0x29) = 7;
        *(undefined1 *)(param_2 + 0x2d) = 9;
        *(ulonglong *)(param_2 + 0x38) =
             (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 8) + (longlong)cVar4;
      }
    }
    else if (uVar10 != 1) {
      if (uVar10 == 2) {
        bVar2 = insn_get_next_byte(param_2);
        *(ulonglong *)(param_2 + 0x30) = (ulonglong)bVar2;
        *(undefined1 *)(param_2 + 0x29) = 5;
        *(undefined1 *)(param_2 + 0x2d) = 0;
      }
      else if (uVar10 == 4) {
        if ((uVar12 != 0x8f) ||
           ((uVar8 = get_flags_ex(*(longlong *)(param_2 + 0x10) + 1,4),
            ((uint)uVar8 & 0x600) != 0x600 && ((uVar8 >> 0xc & 1) == 0)))) goto LAB_130002141;
        *(undefined2 *)(param_2 + 0x18) = 0xd2;
      }
      else if (uVar10 == 8) {
        FUN_130002a70(param_2,param_2 + 0x28);
      }
      else {
        if (uVar10 != 0x10) goto LAB_130002414;
        if (((uVar12 != 6) && (uVar12 != 0x16)) && (uVar12 != 0x4a)) {
          uVar10 = insn_get_next_word(param_2);
          lVar7 = param_2 + 0x28;
          goto LAB_1300022df;
        }
        uVar10 = insn_get_next_word(param_2);
        *(ulonglong *)(param_2 + 0x38) = (ulonglong)uVar10;
        *(undefined1 *)(param_2 + 0x29) = 7;
        *(undefined1 *)(param_2 + 0x2d) = 9;
        if (*(short *)(param_2 + 0x18) == 0x2d) {
          bVar2 = insn_get_next_byte(param_2);
          *(ulonglong *)(param_2 + 0x58) = (ulonglong)bVar2;
          *(undefined1 *)(param_2 + 0x51) = 5;
          *(undefined1 *)(param_2 + 0x55) = 0;
        }
      }
    }
    goto LAB_1300022eb;
  }
  if (uVar10 == 0x40) {
    sVar6 = insn_get_next_word(param_2);
    *(undefined1 *)(param_2 + 0x29) = 7;
    *(undefined1 *)(param_2 + 0x2d) = 9;
    *(ulonglong *)(param_2 + 0x38) =
         (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 8) + (longlong)sVar6;
    goto LAB_1300022eb;
  }
  if (uVar10 == 0x80) {
    uVar8 = FUN_130002810(param_2,param_2 + 0x28,0);
    if ((char)uVar8 == '\0') {
switchD_130001a4f_caseD_0:
      return 0;
    }
    if ((uVar12 == 0x4b) && ((*(byte *)(param_2 + 0x48) & 4) == 0)) {
      bVar2 = insn_get_next_byte(param_2);
      *(ulonglong *)(param_2 + 0x58) = (ulonglong)bVar2;
      *(undefined1 *)(param_2 + 0x51) = 5;
      *(undefined1 *)(param_2 + 0x55) = 0;
    }
    goto LAB_1300022eb;
  }
  if (uVar10 == 0x100) {
    uVar12 = insn_get_next_byte(param_2);
    switch(uVar12 & 0xe0) {
    case 0:
      *(undefined2 *)(param_2 + 0x18) = 0x3f;
      break;
    case 0x20:
      *(undefined2 *)(param_2 + 0x18) = 0x40;
      break;
    case 0x40:
      *(undefined2 *)(param_2 + 0x18) = 0xbf;
      break;
    case 0x60:
      *(undefined2 *)(param_2 + 0x18) = 0xc1;
      break;
    case 0x80:
      *(undefined2 *)(param_2 + 0x18) = 0x55;
      break;
    case 0xa0:
      *(undefined2 *)(param_2 + 0x18) = 0x56;
      break;
    default:
      goto switchD_130001a4f_caseD_0;
    }
    switch(uVar12 & 0xf) {
    case 0:
      uVar3 = 0;
      *(undefined2 *)(param_2 + 0x2e) = 0;
      goto LAB_130002003;
    case 1:
      *(undefined2 *)(param_2 + 0x2e) = 1;
      uVar3 = 0;
      goto LAB_130002003;
    default:
      goto switchD_130001a4f_caseD_0;
    case 4:
      *(undefined2 *)(param_2 + 0x2e) = 2;
      break;
    case 5:
      *(undefined2 *)(param_2 + 0x2e) = 3;
      break;
    case 6:
      *(undefined2 *)(param_2 + 0x2e) = 4;
      break;
    case 7:
      *(undefined2 *)(param_2 + 0x2e) = 5;
    }
    uVar3 = 1;
LAB_130002003:
    *(undefined1 *)(param_2 + 0x29) = 1;
    *(undefined1 *)(param_2 + 0x2d) = uVar3;
    bVar2 = insn_get_next_byte(param_2);
    *(undefined1 *)(param_2 + 0x51) = 7;
    *(undefined1 *)(param_2 + 0x55) = 9;
    uVar13 = bVar2 | 0xffffff00;
    if ((uVar12 & 0x10) == 0) {
      uVar13 = (uint)bVar2;
    }
    *(ulonglong *)(param_2 + 0x60) =
         (longlong)(int)uVar13 + (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 8)
    ;
    goto LAB_1300022eb;
  }
  if (uVar10 != 0x200) goto LAB_130002414;
  bVar2 = insn_get_next_byte(param_2);
  switch(bVar2) {
  case 2:
    *(undefined2 *)(param_2 + 0x18) = 0xbd;
    break;
  default:
    uVar12 = (uint)bVar2;
    uVar5 = 0xc2;
    if (0x7f < uVar12) {
      uVar5 = 0x53;
    }
    uVar13 = uVar12 & 0x7f;
    *(undefined2 *)(param_2 + 0x18) = uVar5;
    iVar11 = 0x15;
    switch(uVar13) {
    case 0x28:
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined2 *)(param_2 + 0x2e) = 0x15;
      goto LAB_130001e63;
    case 0x29:
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined2 *)(param_2 + 0x2e) = 0xf;
      goto LAB_130001e63;
    case 0x2a:
    case 0x2b:
    case 0x2c:
    case 0x2d:
    case 0x2e:
    case 0x2f:
      *(undefined1 *)(param_2 + 0x29) = 1;
      iVar9 = 8;
      uVar3 = 1;
      goto LAB_130001e47;
    default:
      *(undefined1 *)(param_2 + 0x29) = 1;
      iVar9 = *(int *)(&DAT_130009d28 + (ulonglong)(bVar2 >> 4 & 7) * 4);
      if (((iVar9 == 0) || (iVar9 == 1)) || (iVar9 == 7)) {
        uVar3 = 0;
      }
      else {
        uVar3 = 1;
      }
LAB_130001e47:
      *(undefined1 *)(param_2 + 0x2d) = uVar3;
      *(short *)(param_2 + 0x2e) = (short)iVar9;
      if (uVar13 - 10 < 0x42) goto LAB_130001e63;
      break;
    case 0x38:
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined2 *)(param_2 + 0x2e) = 0x17;
      goto LAB_130001e63;
    case 0x39:
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined2 *)(param_2 + 0x2e) = 0x11;
      goto LAB_130001e63;
    case 0x3c:
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined2 *)(param_2 + 0x2e) = 9;
LAB_130001e63:
                    /* WARNING: Could not find normalized switch variable to match jumptable */
      switch(uVar13) {
      case 0:
        *(undefined1 *)(param_2 + 0x51) = 1;
        uVar3 = 1;
        break;
      case 1:
        *(undefined1 *)(param_2 + 0x51) = 1;
        iVar11 = 0x16;
        uVar3 = 1;
        break;
      default:
        goto switchD_130001e79_caseD_2;
      case 3:
        *(undefined1 *)(param_2 + 0x51) = 1;
        iVar11 = 0x12;
        uVar3 = 1;
        break;
      case 4:
        *(undefined1 *)(param_2 + 0x51) = 1;
        iVar11 = 0x13;
        uVar3 = 1;
        break;
      case 5:
        *(undefined1 *)(param_2 + 0x51) = 1;
        iVar11 = 0x14;
        uVar3 = 1;
        break;
      case 0x10:
        *(undefined1 *)(param_2 + 0x51) = 1;
        iVar11 = 0xf;
        uVar3 = 1;
        break;
      case 0x11:
        *(undefined1 *)(param_2 + 0x51) = 1;
        iVar11 = 0x10;
        uVar3 = 1;
        break;
      case 0x13:
        *(undefined1 *)(param_2 + 0x51) = 1;
        iVar11 = 0xc;
        uVar3 = 1;
        break;
      case 0x14:
        *(undefined1 *)(param_2 + 0x51) = 1;
        iVar11 = 0xd;
        uVar3 = 1;
        break;
      case 0x15:
        *(undefined1 *)(param_2 + 0x51) = 1;
        iVar11 = 0xe;
        uVar3 = 1;
        break;
      case 0x41:
        *(undefined1 *)(param_2 + 0x51) = 1;
        iVar11 = 9;
        uVar3 = 1;
      }
      goto LAB_130001f06;
    case 0x58:
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined2 *)(param_2 + 0x2e) = 0x12;
      break;
    case 0x59:
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined2 *)(param_2 + 0x2e) = 0xc;
      break;
    case 0x68:
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined2 *)(param_2 + 0x2e) = 0x13;
      break;
    case 0x69:
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined2 *)(param_2 + 0x2e) = 0xd;
      break;
    case 0x78:
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined2 *)(param_2 + 0x2e) = 0x14;
      break;
    case 0x79:
      *(undefined1 *)(param_2 + 0x29) = 1;
      *(undefined1 *)(param_2 + 0x2d) = 1;
      *(undefined2 *)(param_2 + 0x2e) = 0xe;
    }
switchD_130001e79_caseD_2:
    *(undefined1 *)(param_2 + 0x51) = 1;
    iVar11 = *(int *)(&DAT_130009d50 + (ulonglong)(uVar12 & 0xf) * 4);
    if (((iVar11 == 0) || (iVar11 == 1)) || (iVar11 == 7)) {
      uVar3 = 0;
    }
    else {
      uVar3 = 1;
    }
LAB_130001f06:
    *(undefined1 *)(param_2 + 0x55) = uVar3;
    sVar6 = (short)iVar11;
    *(short *)(param_2 + 0x56) = sVar6;
    if (((*(short *)(param_2 + 0x18) == 0xc2) &&
        ((*(ushort *)(param_2 + 0x2e) < 2 || (*(ushort *)(param_2 + 0x2e) == 7)))) &&
       (((ushort)(sVar6 - 2U) < 4 || (sVar6 == 10)))) {
      *(undefined2 *)(param_2 + 0x18) = 0xb0;
    }
    break;
  case 0x20:
    *(undefined2 *)(param_2 + 0x18) = 0xc3;
    break;
  case 0x57:
    *(undefined2 *)(param_2 + 0x18) = 0xca;
    break;
  case 0x67:
    *(undefined2 *)(param_2 + 0x18) = 0xcb;
    break;
  case 0x75:
    *(undefined2 *)(param_2 + 0x18) = 200;
    break;
  case 0x76:
    *(undefined2 *)(param_2 + 0x18) = 0xc9;
    break;
  case 0xc5:
    *(undefined2 *)(param_2 + 0x18) = 0xcf;
    break;
  case 0xc6:
    *(undefined2 *)(param_2 + 0x18) = 0xd0;
  }
LAB_1300022eb:
  sVar6 = *(short *)(param_2 + 0x18);
  if (sVar6 == 0xb) {
    cVar4 = get_byte(*(longlong *)(param_2 + 0x10) + 1);
    if (cVar4 == -0x11) {
      *(undefined2 *)(param_2 + 0x18) = 0x30;
    }
    else if (cVar4 == -3) {
      *(undefined2 *)(param_2 + 0x18) = 0x34;
    }
    else {
      if (cVar4 != -2) goto LAB_1300023f0;
      *(undefined2 *)(param_2 + 0x18) = 0x2f;
    }
  }
  else if (sVar6 == 0x79) {
    cVar4 = get_byte(*(longlong *)(param_2 + 0x10) + 1);
    if (cVar4 == -0x7f) {
      *(undefined2 *)(param_2 + 0x18) = 0x5c;
    }
    else {
      if (cVar4 != -0x61) goto LAB_1300023f0;
      *(undefined2 *)(param_2 + 0x18) = 0x44;
    }
  }
  else if (sVar6 == 0x7a) {
    cVar4 = get_byte(*(longlong *)(param_2 + 0x10) + 1);
    if (cVar4 != -0x1b) goto LAB_1300023f0;
    *(undefined2 *)(param_2 + 0x18) = 2;
  }
  else if (sVar6 == 0x7b) {
    cVar4 = get_byte(*(longlong *)(param_2 + 0x10) + 1);
    if (cVar4 != -0x13) goto LAB_1300023f0;
    *(undefined2 *)(param_2 + 0x18) = 3;
  }
  else {
    if (sVar6 != 0x92) goto LAB_1300023f0;
    cVar4 = get_byte(*(longlong *)(param_2 + 0x10) + 1);
    if (cVar4 == '\x01') {
      *(undefined2 *)(param_2 + 0x18) = 0xad;
    }
    else if (cVar4 == '\x02') {
      *(undefined2 *)(param_2 + 0x18) = 0xaf;
    }
    else {
      if (cVar4 != '\x10') goto LAB_1300023f0;
      *(undefined2 *)(param_2 + 0x18) = 0xae;
    }
  }
  *(undefined1 *)(param_2 + 0x29) = 0;
LAB_1300023f0:
  return *(undefined2 *)(param_2 + 0x1a);
}

