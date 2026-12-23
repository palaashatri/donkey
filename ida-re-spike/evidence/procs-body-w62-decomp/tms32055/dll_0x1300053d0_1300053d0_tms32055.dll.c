// requested: 0x1300053d0
// resolved: FUN_1300053d0 @ 1300053d0


undefined8 FUN_1300053d0(longlong param_1,longlong *param_2)

{
  ushort uVar1;
  short sVar2;
  short sVar3;
  longlong lVar4;
  char cVar5;
  int iVar6;
  undefined8 uVar7;
  ulonglong uVar8;
  uint uVar9;
  
  lVar4 = *(longlong *)(param_1 + 0x10);
  uVar1 = *(ushort *)(param_2 + 3);
  if (((int)(uint)uVar1 < *(int *)(lVar4 + 0x68)) || (*(int *)(lVar4 + 0x6c) <= (int)(uint)uVar1)) {
    uVar9 = 0;
  }
  else {
    uVar9 = *(uint *)(*(longlong *)(lVar4 + 0x70) + 8 +
                     (longlong)(int)((uint)uVar1 - *(int *)(lVar4 + 0x68)) * 0x10);
  }
  *(byte *)(param_1 + 0x103) = ~(byte)uVar9 & 1;
  uVar7 = get_flags_ex(param_2[2],0);
  if ((uVar9 >> 8 & 1) != 0) {
    FUN_1300058a0(param_1,param_2,(byte *)(param_2 + 5),uVar7,1);
  }
  if ((uVar9 >> 9 & 1) != 0) {
    FUN_1300058a0(param_1,param_2,(byte *)(param_2 + 10),uVar7,1);
  }
  if ((uVar9 >> 10 & 1) != 0) {
    FUN_1300058a0(param_1,param_2,(byte *)(param_2 + 0xf),uVar7,1);
  }
  if ((uVar9 >> 0xb & 1) != 0) {
    FUN_1300058a0(param_1,param_2,(byte *)(param_2 + 0x14),uVar7,1);
  }
  if ((uVar9 >> 0xc & 1) != 0) {
    FUN_1300058a0(param_1,param_2,(byte *)(param_2 + 0x19),uVar7,1);
  }
  if ((uVar9 >> 0xd & 1) != 0) {
    FUN_1300058a0(param_1,param_2,(byte *)(param_2 + 0x1e),uVar7,1);
  }
  if ((uVar9 & 4) != 0) {
    FUN_1300058a0(param_1,param_2,(byte *)(param_2 + 5),uVar7,0);
  }
  if ((uVar9 & 8) != 0) {
    FUN_1300058a0(param_1,param_2,(byte *)(param_2 + 10),uVar7,0);
  }
  if ((uVar9 & 0x10) != 0) {
    FUN_1300058a0(param_1,param_2,(byte *)(param_2 + 0xf),uVar7,0);
  }
  if ((uVar9 & 0x20) != 0) {
    FUN_1300058a0(param_1,param_2,(byte *)(param_2 + 0x14),uVar7,0);
  }
  if ((uVar9 & 0x40) != 0) {
    FUN_1300058a0(param_1,param_2,(byte *)(param_2 + 0x19),uVar7,0);
  }
  if ((char)(byte)uVar9 < '\0') {
    FUN_1300058a0(param_1,param_2,(byte *)(param_2 + 0x1e),uVar7,0);
  }
  sVar3 = (short)param_2[3];
  if ((((sVar3 == 0xcf) || (sVar3 == 0xd0)) && (*(char *)((longlong)param_2 + 0x29) == '\x01')) &&
     (sVar2 = *(short *)((longlong)param_2 + 0x2e), (ushort)(sVar2 - 0x86U) < 2)) {
    uVar7 = get_item_end(param_2[2]);
    split_sreg_range(uVar7,sVar2,sVar3 != 0xcf,3,0);
  }
  if ((((short)param_2[3] == 0xe7) && (*(char *)((longlong)param_2 + 0x51) == '\x01')) &&
     (*(char *)((longlong)param_2 + 0x29) == '\x05')) {
    uVar7 = 0x88;
    sVar3 = *(short *)((longlong)param_2 + 0x56);
    if (sVar3 == 0x88) {
      uVar9 = (uint)*(ushort *)(param_2 + 6);
    }
    else {
      uVar7 = 0x89;
      if (sVar3 == 0x89) {
        uVar9 = *(uint *)(param_2 + 6) & 0x7f;
      }
      else {
        uVar7 = 0x8a;
        if (sVar3 != 0x8a) goto LAB_130005668;
        uVar9 = *(uint *)(param_2 + 6) & 0x1ff;
      }
    }
    split_sreg_range((ulonglong)*(ushort *)((longlong)param_2 + 0x1a) + param_2[2],uVar7,uVar9,3,0);
  }
LAB_130005668:
  if (*(char *)(param_1 + 0x103) != '\0') {
    cVar5 = segtype(param_2[2]);
    if (cVar5 == '\x01') {
      *(undefined1 *)(param_1 + 0x103) = 0;
    }
    if (*(char *)(param_1 + 0x103) != '\0') {
      add_cref(param_2[2],(ulonglong)*(ushort *)((longlong)param_2 + 0x1a) + param_2[2],0x15);
    }
  }
  cVar5 = getinf_flag(10,0x1000);
  if ((cVar5 != '\0') && (iVar6 = get_auto_state(), iVar6 == 0x28)) {
    if (*(char *)(param_1 + 0x103) == '\0') {
      recalc_spd(param_2[2]);
    }
    else {
      switch((short)param_2[3]) {
      case 0x59:
        if (*(char *)((longlong)param_2 + 0x51) != '\x01') {
          return 1;
        }
        if (*(short *)((longlong)param_2 + 0x56) != 0x43) {
          return 1;
        }
        if (*(char *)((longlong)param_2 + 0x29) != '\x05') {
          return 1;
        }
        uVar8 = param_2[6] * 2;
        break;
      default:
        goto switchD_13000570d_caseD_5a;
      case 0xd2:
      case 0x100:
        uVar8 = 2;
        break;
      case 0xd3:
        uVar8 = 0xfffffffffffffffe;
        break;
      case 0xeb:
        uVar8 = 2;
        if ((*(byte *)((longlong)param_2 + 0x4a) & 8) != 0) {
          uVar8 = 4;
        }
        break;
      case 0xec:
        uVar8 = 4;
        break;
      case 0xed:
        uVar8 = (ulonglong)((uint)~(int)*(char *)((longlong)param_2 + 0x4a) >> 2) &
                0xfffffffffffffffe | 0xfffffffffffffffc;
        break;
      case 0xee:
        uVar8 = 0xfffffffffffffffc;
        break;
      case 0x101:
        uVar8 = 6;
      }
      FUN_130005090((longlong)param_2,uVar8);
    }
  }
switchD_13000570d_caseD_5a:
  return 1;
}

