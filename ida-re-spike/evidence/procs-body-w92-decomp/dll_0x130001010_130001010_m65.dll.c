// requested: 0x130001010
// resolved: FUN_130001010 @ 130001010


undefined2 FUN_130001010(longlong param_1,longlong param_2)

{
  byte bVar1;
  byte bVar2;
  char cVar3;
  ushort uVar4;
  ulonglong uVar5;
  undefined *puVar6;
  bool bVar7;
  
  *(undefined1 *)(param_2 + 0x2d) = 0;
  bVar2 = insn_get_next_byte(param_2);
  puVar6 = &DAT_1300042f0;
  if (*(char *)(param_1 + 0x78) != '\0') {
    puVar6 = &DAT_1300043f0;
  }
  bVar1 = puVar6[bVar2];
  *(ushort *)(param_2 + 0x18) = (ushort)bVar1;
  if (bVar1 == 0) {
    return 0;
  }
  switch(bVar2 & 0x1f) {
  default:
    switch(bVar1) {
    case 0xf:
    case 0x36:
    case 0x37:
    case 0x75:
      break;
    default:
      *(undefined1 *)(param_2 + 0x29) = 5;
      bVar2 = insn_get_next_byte(param_2);
      *(ulonglong *)(param_2 + 0x30) = (ulonglong)bVar2;
      break;
    case 0x24:
      *(undefined1 *)(param_2 + 0x2d) = 9;
      *(undefined1 *)(param_2 + 0x29) = 7;
      uVar4 = insn_get_next_word(param_2);
      uVar5 = (ulonglong)uVar4;
      goto LAB_1300012a3;
    case 0x74:
      goto switchD_130001082_caseD_10;
    }
    goto switchD_1300010d5_caseD_f;
  case 1:
  case 3:
    *(undefined1 *)(param_2 + 0x29) = 4;
    *(ushort *)(param_2 + 0x2e) = (bVar1 == 0x26) + 5;
    break;
  case 4:
  case 5:
  case 6:
  case 7:
    goto switchD_130001082_caseD_4;
  case 8:
  case 0x18:
  case 0x1a:
    bVar7 = (bVar1 - 0x1a & 0xfb) == 0;
LAB_1300010a0:
    if (!bVar7) goto switchD_1300010d5_caseD_f;
    goto LAB_1300010a6;
  case 10:
    if (((bVar1 != 6) && (bVar1 != 0x2a)) && (bVar1 != 0x33)) {
      bVar7 = bVar1 == 0x34;
      goto LAB_1300010a0;
    }
LAB_1300010a6:
    *(undefined1 *)(param_2 + 0x29) = 1;
    *(undefined2 *)(param_2 + 0x2e) = 0;
    goto switchD_1300010d5_caseD_f;
  case 0xc:
  case 0xd:
  case 0xe:
    goto switchD_130001082_caseD_c;
  case 0xf:
    if (*(char *)(param_1 + 0x78) != '\0') {
LAB_130001140:
      *(undefined1 *)(param_2 + 0x29) = 2;
      bVar2 = insn_get_next_byte(param_2);
      *(ulonglong *)(param_2 + 0x38) = (ulonglong)bVar2;
      *(undefined1 *)(param_2 + 0x55) = 9;
      *(undefined1 *)(param_2 + 0x51) = 7;
      cVar3 = insn_get_next_byte(param_2);
      *(ulonglong *)(param_2 + 0x60) =
           (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 8) + (longlong)cVar3;
      goto switchD_1300010d5_caseD_f;
    }
    goto switchD_130001082_caseD_c;
  case 0x10:
switchD_130001082_caseD_10:
    *(undefined1 *)(param_2 + 0x2d) = 9;
    *(undefined1 *)(param_2 + 0x29) = 7;
    cVar3 = insn_get_next_byte(param_2);
    *(ulonglong *)(param_2 + 0x38) =
         (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 8) + (longlong)cVar3;
    goto switchD_1300010d5_caseD_f;
  case 0x11:
  case 0x13:
    *(undefined1 *)(param_2 + 0x29) = 4;
    *(undefined2 *)(param_2 + 0x2e) = 6;
    break;
  case 0x12:
    *(undefined4 *)(param_2 + 0x1c) = 1;
    goto switchD_130001082_caseD_4;
  case 0x14:
  case 0x15:
  case 0x16:
switchD_130001082_caseD_14:
    *(undefined1 *)(param_2 + 0x29) = 4;
    *(undefined2 *)(param_2 + 0x2e) = 7;
    if (((byte)(bVar1 - 0x26) < 0x20) && ((0x80040005U >> (bVar1 - 0x26 & 0x1f) & 1) != 0)) {
      *(undefined2 *)(param_2 + 0x2e) = 8;
    }
    else if (bVar1 == 0x6f) goto switchD_130001082_caseD_4;
    break;
  case 0x17:
    if (*(char *)(param_1 + 0x78) == '\0') goto switchD_130001082_caseD_14;
switchD_130001082_caseD_4:
    *(undefined1 *)(param_2 + 0x29) = 2;
    break;
  case 0x19:
  case 0x1b:
    if (bVar1 == 0x76) goto switchD_1300010d5_caseD_f;
    *(undefined1 *)(param_2 + 0x29) = 4;
    *(undefined2 *)(param_2 + 0x2e) = 2;
    uVar4 = insn_get_next_word(param_2);
    uVar5 = (ulonglong)uVar4;
    goto LAB_1300012a3;
  case 0x1c:
  case 0x1d:
  case 0x1e:
    goto switchD_130001082_caseD_1c;
  case 0x1f:
    if (*(char *)(param_1 + 0x78) != '\0') goto LAB_130001140;
switchD_130001082_caseD_1c:
    *(undefined1 *)(param_2 + 0x29) = 4;
    *(undefined2 *)(param_2 + 0x2e) = 1;
    switch(bVar1) {
    case 0x23:
      *(undefined2 *)(param_2 + 0x2e) = 5;
    default:
switchD_1300011a4_caseD_24:
      uVar4 = insn_get_next_word(param_2);
      uVar5 = (ulonglong)uVar4;
      goto LAB_1300012a3;
    case 0x26:
    case 0x28:
    case 0x3e:
    case 0x40:
      *(undefined2 *)(param_2 + 0x2e) = 2;
      uVar4 = insn_get_next_word(param_2);
      uVar5 = (ulonglong)uVar4;
      goto LAB_1300012a3;
    case 0x6d:
      if (bVar2 == 0x9e) goto switchD_1300011a4_caseD_24;
      break;
    case 0x6f:
      break;
    }
switchD_130001082_caseD_c:
    if (bVar1 == 0x22) {
      *(undefined1 *)(param_2 + 0x2d) = 9;
      *(undefined1 *)(param_2 + 0x29) = 7;
      uVar4 = insn_get_next_word(param_2);
      uVar5 = (ulonglong)uVar4;
    }
    else {
      if (bVar1 == 0x23) {
        *(undefined1 *)(param_2 + 0x2d) = 1;
        *(undefined4 *)(param_2 + 0x1c) = 1;
      }
      *(undefined1 *)(param_2 + 0x29) = 2;
      uVar4 = insn_get_next_word(param_2);
      uVar5 = (ulonglong)uVar4;
    }
    goto LAB_1300012a3;
  }
  bVar2 = insn_get_next_byte(param_2);
  uVar5 = (ulonglong)bVar2;
LAB_1300012a3:
  *(ulonglong *)(param_2 + 0x38) = uVar5;
switchD_1300010d5_caseD_f:
  if (*(short *)(param_2 + 0x18) == 0x2c) {
    *(undefined1 *)(param_2 + 0x29) = 0;
  }
  return *(undefined2 *)(param_2 + 0x1a);
}

