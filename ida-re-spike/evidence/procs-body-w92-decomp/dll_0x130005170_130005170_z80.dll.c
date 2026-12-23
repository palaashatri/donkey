// requested: 0x130005170
// resolved: FUN_130005170 @ 130005170


undefined8
FUN_130005170(longlong *param_1,undefined1 *param_2,undefined8 param_3,IMAGE_DOS_HEADER *param_4)

{
  bool bVar1;
  char cVar2;
  undefined1 uVar3;
  int iVar4;
  ulonglong in_RAX;
  undefined8 uVar5;
  undefined *puVar6;
  longlong lVar7;
  longlong lVar8;
  undefined1 local_res10 [8];
  undefined1 *local_38;
  longlong local_30;
  undefined8 local_28;
  
  if ((param_2[4] & 8) == 0) goto switchD_1300051b7_caseD_0;
  switch((ulonglong)(byte)param_2[1]) {
  case 0:
    goto switchD_1300051b7_caseD_0;
  case 1:
    uVar5 = FUN_130004b90(param_1,(uint)*(ushort *)(param_2 + 6));
    return CONCAT71((int7)((ulonglong)uVar5 >> 8),1);
  case 2:
    if (((*(byte *)(param_1[0x4d] + 0xe0) & 0x3b) != 0) &&
       ((*(byte *)(*(longlong *)(param_1[0x4d] + 0x18) + 4) & 0x40) == 0)) {
      uVar5 = 0x28;
      if ((*(ushort *)(param_1[0x4f] + 4) & 0x400) != 0) {
        uVar5 = 0x5b;
      }
      (**(code **)(*param_1 + 0x18))(param_1,uVar5);
    }
  case 7:
    lVar8 = *(longlong *)(param_2 + 0x10);
    if (param_2[1] == '\a') {
      lVar8 = map_code_ea(param_1 + 0x1c,lVar8,*param_2);
    }
    else {
      lVar7 = calc_dataseg(param_1 + 0x1c,*param_2,0xffffffff);
      lVar8 = lVar7 * 0x10 + lVar8;
    }
    if ((lVar8 == param_1[0x1e]) && (lVar7 = *(longlong *)(param_1[0x4f] + 0xb8), lVar7 != 0)) {
      lVar8 = (**(code **)(*param_1 + 0x30))(param_1,lVar7,0);
    }
    else {
      lVar8 = (**(code **)(*param_1 + 0x70))(param_1,param_2,lVar8,*(undefined8 *)(param_2 + 0x10));
      if ((char)lVar8 == '\0') {
        (**(code **)(*param_1 + 0x38))(param_1,0x12);
        (**(code **)(*param_1 + 0x60))(param_1,*(undefined8 *)(param_2 + 0x10),0x10);
        (**(code **)(*param_1 + 0x40))(param_1,0x12);
        lVar8 = remember_problem(2,param_1[0x1e],0);
      }
    }
    if (((param_2[1] == '\x02') && (lVar8 = param_1[0x4d], (*(byte *)(lVar8 + 0xe0) & 0x3b) != 0))
       && (lVar8 = *(longlong *)(lVar8 + 0x18), (*(byte *)(lVar8 + 4) & 0x40) == 0)) {
      lVar8 = param_1[0x4f];
LAB_13000560e:
      uVar5 = 0x29;
      if ((*(ushort *)(lVar8 + 4) & 0x400) != 0) {
        uVar5 = 0x5d;
      }
      uVar5 = (**(code **)(*param_1 + 0x18))(param_1,uVar5);
      return CONCAT71((int7)((ulonglong)uVar5 >> 8),1);
    }
    break;
  case 3:
    if (((*(byte *)(param_1[0x4d] + 0xe0) & 0x3b) == 0) ||
       ((*(byte *)(*(longlong *)(param_1[0x4d] + 0x18) + 4) & 0x40) != 0)) {
      if (*(ushort *)(param_2 + 6) == 10) {
        uVar5 = (**(code **)(*param_1 + 0x30))(param_1,&DAT_13000bd28,0x21);
        return CONCAT71((int7)((ulonglong)uVar5 >> 8),1);
      }
      uVar5 = FUN_130004b90(param_1,(uint)*(ushort *)(param_2 + 6));
      return CONCAT71((int7)((ulonglong)uVar5 >> 8),1);
    }
    uVar5 = 0x28;
    if ((*(ushort *)(param_1[0x4f] + 4) & 0x400) != 0) {
      uVar5 = 0x5b;
    }
    (**(code **)(*param_1 + 0x18))(param_1,uVar5);
    FUN_130004b90(param_1,(uint)*(ushort *)(param_2 + 6));
    lVar8 = param_1[0x4f];
    goto LAB_13000560e;
  case 4:
    if ((*(byte *)(param_1[0x4f] + 4) & 0x10) != 0) {
      (**(code **)(*param_1 + 0x10))(param_1,param_2,0xa0);
    }
    if ((*(byte *)(param_1[0x4d] + 0xe0) & 0x20) == 0) {
      (**(code **)(*param_1 + 0x18))(param_1,0x28);
    }
    FUN_130004b90(param_1,(uint)*(ushort *)(param_2 + 6));
    if ((*(byte *)(param_1[0x4f] + 4) & 0x10) == 0) {
      local_38 = (undefined *)0x0;
      local_30 = 0;
      local_28 = 0;
      cVar2 = is_off(param_1[0x5a],*param_2);
      if ((cVar2 == '\0') ||
         (iVar4 = get_offset_expression
                            (&local_38,param_1[0x1e],*param_2,
                             (longlong)(char)param_2[2] + param_1[0x1e],
                             *(undefined8 *)(param_2 + 0x10),0), iVar4 == 0)) {
        (**(code **)(*param_1 + 0x10))
                  (param_1,param_2,
                   (*(ushort *)(param_1[0x4f] + 4) & 0x100 | 0x2080) >> 6 |
                   ((*(uint *)((longlong)param_1 + 0xfc) & 1) + 1) * 0x10);
      }
      else {
        (**(code **)(*param_1 + 0x18))(param_1,0x2b);
        puVar6 = &DAT_13000bdc4;
        if (local_30 != 0) {
          puVar6 = local_38;
        }
        (**(code **)(*param_1 + 0x30))(param_1,puVar6,0);
      }
      if (local_38 != (undefined *)0x0) {
        local_30 = 0;
        qfree();
      }
    }
    lVar8 = param_1[0x4d];
    if ((*(byte *)(lVar8 + 0xe0) & 0x20) == 0) {
      uVar5 = (**(code **)(*param_1 + 0x18))(param_1,0x29);
      return CONCAT71((int7)((ulonglong)uVar5 >> 8),1);
    }
    break;
  case 5:
    puVar6 = (undefined *)0x0;
    bVar1 = false;
    lVar8 = param_1[0x4d];
    if ((*(byte *)(lVar8 + 0xe0) & 0x3b) == 0) goto LAB_1300054a6;
    switch((short)param_1[0x1f]) {
    case 0x1b:
    case 0x30:
    case 0xe6:
    case 0xe7:
      goto switchD_130005435_caseD_1b;
    default:
      if ((*(byte *)(param_1[0x4f] + 4) & 8) == 0) goto LAB_1300054a6;
      (**(code **)(*param_1 + 0x18))(param_1,0x23);
      break;
    case 0x41:
      if ((*(byte *)(*(longlong *)(lVar8 + 0x18) + 4) & 0x40) != 0) {
        uVar3 = get_radix(param_1[0x5a],*param_2);
        uVar5 = (**(code **)(*param_1 + 0x68))(param_1,*(ulonglong *)(param_2 + 8) >> 3,uVar3);
        return CONCAT71((int7)((ulonglong)uVar5 >> 8),1);
      }
      break;
    case 0x52:
    case 0x60:
    case 0x73:
    case 0x83:
      break;
    case 0x8b:
    case 0x91:
      puVar6 = FUN_130005e20(lVar8);
      goto switchD_130005435_caseD_1b;
    }
    lVar8 = *param_1;
LAB_1300054d7:
    lVar8 = (**(code **)(lVar8 + 0x10))(param_1,param_2,0);
LAB_1300054e3:
    if (bVar1) {
      uVar5 = (**(code **)(*param_1 + 0x18))(param_1,0x29);
      return CONCAT71((int7)((ulonglong)uVar5 >> 8),1);
    }
    break;
  default:
    lVar8 = FUN_130002ce0("bad optype %x",(ulonglong)(byte)param_2[1],param_3,
                          &IMAGE_DOS_HEADER_130000000);
    break;
  case 8:
    in_RAX = (ulonglong)*(ushort *)(param_2 + 6);
    if (*(ushort *)(param_2 + 6) != 8) {
      qstrncpy(local_res10,(&PTR_DAT_13000bcd0)[in_RAX],3);
      if ((*(byte *)(param_1[0x4f] + 4) & 0x20) != 0) {
        qstrupr(local_res10);
      }
      uVar5 = (**(code **)(*param_1 + 0x30))(param_1,local_res10,0x20);
      return CONCAT71((int7)((ulonglong)uVar5 >> 8),1);
    }
    goto switchD_1300051b7_caseD_0;
  }
  return CONCAT71((int7)((ulonglong)lVar8 >> 8),1);
switchD_130005435_caseD_1b:
  if ((*(byte *)(*(longlong *)(param_1[0x4d] + 0x18) + 4) & 0x40) == 0) {
    (**(code **)(*param_1 + 0x18))
              (param_1,CONCAT71((int7)((ulonglong)*(longlong *)(param_1[0x4d] + 0x18) >> 8),0x28));
    bVar1 = true;
  }
LAB_1300054a6:
  lVar8 = *param_1;
  if (puVar6 == (undefined *)0x0) goto LAB_1300054d7;
  lVar8 = (**(code **)(lVar8 + 0x30))(param_1,puVar6,0x22);
  goto LAB_1300054e3;
switchD_1300051b7_caseD_0:
  return in_RAX & 0xffffffffffffff00;
}

