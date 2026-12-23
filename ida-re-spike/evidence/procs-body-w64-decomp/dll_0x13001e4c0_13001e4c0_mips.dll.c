// requested: 0x13001e4c0
// resolved: FUN_13001e4c0 @ 13001e4c0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

ulonglong FUN_13001e4c0(ulonglong param_1,longlong param_2,ulonglong *param_3,ulonglong param_4)

{
  undefined8 uVar1;
  undefined1 *puVar2;
  byte *pbVar3;
  undefined4 *puVar4;
  ulonglong *puVar5;
  longlong *plVar6;
  uint *puVar7;
  code *pcVar8;
  char *pcVar9;
  char cVar10;
  bool bVar11;
  byte bVar12;
  undefined2 uVar13;
  ushort uVar14;
  uint uVar15;
  int iVar16;
  undefined4 uVar17;
  undefined8 *puVar18;
  longlong lVar19;
  size_t sVar20;
  char *pcVar21;
  ulonglong uVar22;
  undefined8 uVar23;
  undefined6 extraout_var;
  ulonglong uVar24;
  longlong lVar25;
  short sVar26;
  char *_Str1;
  undefined *puVar27;
  char *pcVar28;
  ulonglong uVar29;
  undefined1 auStackY_238 [32];
  undefined8 in_stack_fffffffffffffde8;
  byte local_1f8 [8];
  longlong local_1f0;
  char *local_1e8;
  longlong local_1e0;
  undefined8 local_1d8;
  undefined8 local_1c8 [2];
  longlong local_1b8;
  ushort local_1b0;
  ushort local_1ae;
  char local_1a7;
  char local_58;
  undefined7 uStack_57;
  ulonglong local_48;
  
  local_48 = DAT_130052180 ^ (ulonglong)auStackY_238;
  uVar24 = 0;
  iVar16 = 0;
  if (1000 < param_2) {
    if (param_2 < 0xbb9) {
      if (param_2 == 3000) {
        pcVar28 = (char *)*param_3;
        netnode_supset(*(undefined8 *)(param_1 + 0x98),0xffffffffffffffff,pcVar28,0);
        FUN_13001da40(param_1,pcVar28);
      }
      else if (param_2 < 0x7d2) {
        if (param_2 == 0x7d1) {
          FUN_13001db40((longlong *)*param_3,(longlong *)param_3[1],(ulonglong)(byte)param_3[2],
                        param_4);
          return 1;
        }
        if (param_2 == 0x3e9) {
          plVar6 = (longlong *)*param_3;
          lVar25 = FUN_130017df0(param_1,param_3[1]);
          *plVar6 = lVar25;
          return 1;
        }
        if (param_2 == 0x3ef) {
          uVar24 = FUN_130018000(param_1,*param_3,param_3[1],(uint)param_3[2],
                                 CONCAT44((int)((ulonglong)in_stack_fffffffffffffde8 >> 0x20),
                                          (int)param_3[3]),(undefined *)param_3[4],param_3[5]);
          return uVar24 & 0xff;
        }
        if ((param_2 == 0x3f0) &&
           ((*(int *)(param_1 + 0x78) == 1 || (*(int *)(param_1 + 0x78) == 2)))) {
          uVar24 = FUN_130018920(param_1,(undefined8 *)*param_3,(int *)param_3[1],(char *)param_3[2]
                                );
          return (uVar24 & 0xff) * 2 - 1;
        }
      }
      else {
        switch(param_2) {
        case 0x7d2:
          lVar25 = get_first_seg();
          if (lVar25 != 0) {
            uVar15 = 4;
            if (*(char *)(lVar25 + 0x2b) == '\x02') {
              uVar15 = 8;
            }
            return (ulonglong)uVar15;
          }
          if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
            interr(0x27de);
          }
          pcVar8 = (code *)swi(3);
          uVar24 = (*pcVar8)();
          return uVar24;
        case 0x7d4:
          lVar25 = FUN_1300135f0(param_1,(uint *)*param_3,(int)param_3[1]);
          bVar12 = (byte)lVar25;
          goto joined_r0x00013001f46d;
        case 0x7d8:
          uVar24 = FUN_13000fcd0(param_1,(int *)*param_3,(undefined8 *)param_3[1]);
          return (uVar24 & 0xff) * 2 - 1;
        case 0x7d9:
          bVar12 = FUN_13000fcc0(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
          return (ulonglong)bVar12 * 2 - 1;
        case 0x7da:
          bVar12 = FUN_130010080(param_1,(longlong *)*param_3,param_3[1],(ulonglong)(uint)param_3[3]
                                );
          return (ulonglong)bVar12 * 2 - 1;
        case 0x7db:
          uVar24 = FUN_130017bd0((int *)(param_1 + 0x78),(int *)*param_3,(undefined8 *)param_3[1],
                                 (uint)param_3[2]);
          return (uVar24 & 0xff) * 2 - 1;
        case 0x7dc:
          plVar6 = (longlong *)*param_3;
          uVar24 = param_3[1];
          uVar23 = FUN_13001d470(param_1);
          if ((char)uVar23 != '\0') {
            bVar12 = getinf(8);
            FUN_13001d360(param_1,(ulonglong)bVar12,'\0');
          }
          FUN_130018710(param_1,plVar6,uVar24);
          return 1;
        case 0x7df:
          puVar7 = (uint *)*param_3;
          uVar15 = FUN_13001a910(param_1,param_3[1],(longlong *)param_3[2]);
          *puVar7 = uVar15;
          return 1;
        case 0x7e0:
          FUN_13001a8e0(param_1);
          return 1;
        case 0x7e4:
          uVar24 = *param_3;
          uVar29 = param_3[1];
          uVar23 = FUN_130009220((undefined4 *)(param_1 + 0x78));
          if (((int)uVar29 == 0xb0) || ((int)uVar29 == 0x100)) {
            *(longlong *)(uVar24 + 8) = (longlong)(int)uVar23;
            return 1;
          }
          if ((*(int *)(param_1 + 0x78) == 0) || (*(int *)(param_1 + 0x78) == 4)) {
            lVar25 = FUN_130009220((undefined4 *)(param_1 + 0x78));
            *(longlong *)(uVar24 + 8) = lVar25 << 2;
            return 1;
          }
          goto LAB_13001f629;
        }
      }
      goto switchD_13001e547_caseD_6;
    }
    switch(param_2) {
    case 0xbb9:
      if (*(char *)(param_1 + 0x184) == '\0') {
        *(undefined1 *)(param_1 + 0x184) = 1;
        FUN_13001d250((uint *)(param_1 + 0x104));
        bVar12 = getinf(8);
        FUN_13001d360(param_1,(ulonglong)bVar12,'\x01');
      }
      split_sreg_range(*param_3 & 0xfffffffffffffffe,0x43,1,2);
      break;
    case 0xbba:
      FUN_130020250(param_1,*param_3,'\x01');
      return 1;
    case 0xbbb:
      split_sreg_range(*param_3 & 0xfffffffffffffffe,0x43,0,2);
      break;
    case 0xbbc:
      goto switchD_13001e547_caseD_58;
    case 0xbbd:
      bVar12 = FUN_130024d20((undefined4 *)*param_3,param_1,param_3[1]);
      goto joined_r0x00013001f46d;
    case 0xbbe:
      FUN_130024f10((undefined4 *)param_3[1],param_1,*param_3);
      return 1;
    case 0xbbf:
      FUN_130024f90((undefined4 *)param_3[2],(longlong *)*param_3,param_3[1]);
      return 1;
    case 0xbc0:
      uVar23 = FUN_130024600((undefined4 *)*param_3,(ulonglong *)param_3[1],param_3[2]);
      return (ulonglong)((char)uVar23 != '\0');
    case 0xbc1:
      return (ulonglong)*(uint *)(param_1 + 0x78);
    case 0xbc2:
      bVar12 = *(byte *)(param_1 + 0x100) & 1;
joined_r0x00013001f46d:
      if (bVar12 != 0) goto LAB_13001f629;
      break;
    case 0xbc4:
      *(undefined8 *)*param_3 = *(undefined8 *)(param_1 + 0x160);
      return 1;
    case 0xbc5:
      split_sreg_range(*param_3,0x44,param_3[1],3);
      return 1;
    case 0xbc6:
      puVar18 = (undefined8 *)*param_3;
      uVar23 = get_sreg(param_3[1],0x44);
      *puVar18 = uVar23;
      return 1;
    case 0xbc7:
      return (longlong)*(int *)(param_1 + 0x104);
    case 0xbc8:
      *(ulonglong *)(param_1 + 0x178) = *param_3;
      return 1;
    case 0xbc9:
      *(int *)(param_1 + 0x180) = (int)*param_3;
      return 1;
    }
    goto switchD_13001e547_caseD_6;
  }
  if (param_2 == 1000) {
    puVar5 = (ulonglong *)*param_3;
    uVar24 = FUN_130018a30(param_1,param_3[1],(ulonglong)(uint)param_3[2],(undefined *)param_3[3],
                           param_3[4]);
    *puVar5 = uVar24;
    return 1;
  }
  pcVar28 = "";
  uVar29 = 0xffffffffffffffff;
  switch(param_2) {
  case 0:
    hook_event_listener(3,param_1 + 0x80,&LPH,0);
    netnode_check(param_1 + 0x98,"$ mips",0,1);
    FUN_130026ba0(param_1);
    puVar18 = FUN_130027040(param_1);
    *(undefined8 **)(param_1 + 0x270) = puVar18;
    goto switchD_13001e547_caseD_6;
  case 1:
    *(undefined8 *)(param_1 + 0x148) = 0;
    FUN_13001d1c0((longlong *)(param_1 + 0xa0));
    FUN_130026e10(param_1);
    unhook_event_listener(3,param_1 + 0x80);
    clr_module_data(DAT_130052310);
    FUN_130027f90(*(undefined8 **)(param_1 + 0x270));
    goto switchD_13001e547_caseD_6;
  case 2:
    uVar24 = *param_3;
    *(uint *)(param_1 + 0xb8) = (uint)uVar24;
    if ((char)param_3[1] == '\0') {
      uVar24 = FUN_13001d810((ulonglong)(uint)uVar24);
      setinf_flag(3,0x20,uVar24 & 0xff);
    }
    FUN_1300070a0(param_1);
    FUN_13001ccc0(param_1);
    goto switchD_13001e547_caseD_6;
  case 3:
    FUN_13001d470(param_1);
    cVar10 = '\0';
    uVar24 = (ulonglong)(uint)*param_3;
    goto LAB_13001e6f4;
  case 4:
    uVar23 = 0;
    puVar27 = *(undefined **)(param_1 + 0x10);
    FUN_13001cda0(*param_3,(longlong)puVar27,0,param_4);
    if (*(longlong *)(param_1 + 0xa8) != 0) {
      lVar25 = 0;
      do {
        uVar1 = *(undefined8 *)(lVar25 + *(longlong *)(param_1 + 0xa0));
        cVar10 = is_mapped(uVar1);
        if (cVar10 != '\0') {
          puVar27 = (undefined *)0x4;
          uVar15 = get_flags_ex(uVar1);
          if ((uVar15 & 0xc000) != 0x4000) {
            puVar27 = &DAT_13002e979;
            if (*(longlong *)(lVar25 + 0x10 + *(longlong *)(param_1 + 0xa0)) != 0) {
              puVar27 = *(undefined **)(lVar25 + 8 + *(longlong *)(param_1 + 0xa0));
            }
            uVar23 = 0x1000;
            set_name(uVar1);
          }
        }
        uVar24 = uVar24 + 1;
        lVar25 = lVar25 + 0x58;
      } while (uVar24 < *(ulonglong *)(param_1 + 0xa8));
    }
    if (((*(char *)(param_1 + 0x184) != '\0') || (iVar16 = getinf(5), iVar16 == 2)) ||
       (iVar16 = getinf(5), iVar16 == 5)) {
      FUN_13001d430(&DAT_130044c30,puVar27,uVar23,param_4);
    }
    sVar20 = *(size_t *)(param_1 + 0x160);
    set_default_sreg_value(0,0x44);
    FUN_13001d510(param_1);
    FUN_13001df80(param_1,'\x01',sVar20,param_4);
    if (*(char *)(param_1 + 0x184) == '\0') {
      FUN_13001d250((uint *)(param_1 + 0x104));
    }
    bVar12 = getinf(8);
    uVar24 = (ulonglong)bVar12;
    cVar10 = '\x01';
LAB_13001e6f4:
    FUN_13001d360(param_1,uVar24,cVar10);
    goto switchD_13001e547_caseD_6;
  case 5:
    goto switchD_13001e547_caseD_5;
  default:
    goto switchD_13001e547_caseD_6;
  case 8:
    plVar6 = (longlong *)param_3[3];
    lVar25 = FUN_1300202d0(param_1,(char *)*param_3,(uint)param_3[1],(ulonglong *)param_3[2],
                           (char)param_3[4]);
    if (lVar25 == 0) goto LAB_13001f629;
    if (plVar6 != (longlong *)0x0) {
      *plVar6 = lVar25;
    }
    goto LAB_13001f185;
  case 10:
    pbVar3 = (byte *)*param_3;
    uVar23 = FUN_13001d470(param_1);
    if ((char)uVar23 != '\0') {
      bVar12 = getinf(8);
      FUN_13001d360(param_1,(ulonglong)bVar12,'\0');
    }
    iVar16 = FUN_130004a50(param_1,pbVar3,0);
    uVar29 = (ulonglong)iVar16;
    break;
  case 0xb:
    uVar23 = FUN_130011de0(param_1,(undefined8 *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    if ((int)uVar23 != 0) {
      uVar29 = 1;
    }
    break;
  case 0xc:
    FUN_13001af50((longlong *)*param_3);
    uVar29 = 1;
    break;
  case 0xd:
    FUN_13001ae70(param_1,(longlong *)*param_3);
    uVar29 = 1;
    break;
  case 0xe:
    FUN_13001afe0(param_1,(longlong *)*param_3,param_3[1]);
    uVar29 = 1;
    break;
  case 0xf:
    _guard_check_icall();
    uVar29 = 1;
    break;
  case 0x10:
    FUN_13001ad10(param_1,(longlong *)*param_3);
    uVar29 = 1;
    break;
  case 0x11:
    thunk_FUN_13001bb20((longlong *)*param_3);
    uVar29 = 1;
    break;
  case 0x12:
    FUN_13001bd70((longlong *)*param_3);
    uVar29 = 1;
    break;
  case 0x13:
    uVar24 = thunk_FUN_13001be20((longlong *)*param_3,(byte *)param_3[1],&IMAGE_DOS_HEADER_130000000
                                 ,param_4);
    uVar29 = (uVar24 & 0xff) * 2 - 1;
    break;
  case 0x19:
    uVar24 = *param_3;
    *(undefined8 *)
     (uVar24 + 0x38 + (longlong)(0x43 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) * 8) = 0;
    *(undefined8 *)
     (uVar24 + 0x38 + (longlong)(0x44 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) * 8) =
         0xffffffffffffffff;
    set_selector(*(undefined8 *)(uVar24 + 0x30),0);
    goto switchD_13001e547_caseD_6;
  case 0x1c:
    FUN_130011880(param_1,*param_3);
    uVar29 = 1;
    break;
  case 0x20:
    bVar11 = FUN_130016150(param_1,*param_3,(int)param_3[1]);
    uVar29 = (ulonglong)bVar11 * 2 - 1;
    break;
  case 0x21:
    uVar24 = FUN_130014ff0((uint)*(ushort *)(*param_3 + 0x18));
    uVar29 = (uVar24 & 0xff) * 2 - 1;
    break;
  case 0x22:
    uVar24 = *param_3;
    cVar10 = has_insn_feature(*(undefined2 *)(uVar24 + 0x18),2);
    if (cVar10 != '\0') {
      lVar25 = 8;
      if ((*(byte *)(uVar24 + 0x21) & 4) != 0) {
        lVar25 = 6;
      }
      lVar25 = lVar25 + *(longlong *)(uVar24 + 8);
      if (*(short *)(uVar24 + 0x18) == 0xcb) {
        return (longlong)(int)((uint)(*(longlong *)(uVar24 + 0x38) != lVar25) * 2 + -1);
      }
      if (((((*(short *)(uVar24 + 0x18) - 99U & 0xfff7) != 0) ||
           (*(char *)(uVar24 + 0x29) != '\x01')) || (*(short *)(uVar24 + 0x2e) != 0)) ||
         (*(longlong *)(uVar24 + 0x60) != lVar25)) {
        iVar16 = 1;
      }
      uVar29 = (ulonglong)(iVar16 * 2 - 1);
    }
    uVar29 = (ulonglong)(int)uVar29;
    break;
  case 0x24:
    uVar23 = FUN_1300177e0(param_1,(undefined8 *)*param_3);
    uVar29 = (ulonglong)(int)uVar23;
    break;
  case 0x25:
    uVar24 = *param_3;
    uVar29 = param_3[1];
    uVar14 = FUN_130009110(param_1,local_1f8,*(ulonglong *)(uVar24 + 0x10),(ulonglong *)0x0);
    uVar22 = FUN_130009bd0(param_1,uVar14,local_1f8[0]);
    if (((char)uVar22 != '\0') ||
       (((char)uVar29 != '\0' && (bVar12 = FUN_130009b30(param_1,uVar14,local_1f8[0]), bVar12 != 0))
       )) goto LAB_13001f629;
    uVar22 = FUN_130009bd0(param_1,*(ushort *)(uVar24 + 0x18),
                           (byte)((uint)(int)*(char *)(uVar24 + 0x21) >> 2) & 1);
    if (((char)uVar22 != '\0') ||
       (((char)uVar29 != '\0' &&
        (bVar12 = FUN_130009b30(param_1,*(ushort *)(uVar24 + 0x18),
                                (byte)((uint)(int)*(char *)(uVar24 + 0x21) >> 2) & 1), bVar12 != 0))
       )) goto LAB_13001f185;
    goto switchD_13001e547_caseD_6;
  case 0x28:
    uVar24 = FUN_1300186b0(param_1,*param_3,param_3[1]);
    uVar29 = (uVar24 & 0xff) * 2 - 1;
    break;
  case 0x2b:
    uVar13 = FUN_130014a50(param_1,*param_3);
    uVar29 = (ulonglong)(int)CONCAT62(extraout_var,uVar13);
    break;
  case 0x2d:
    puVar5 = (ulonglong *)*param_3;
    puVar2 = (undefined1 *)param_3[1];
    pbVar3 = (byte *)param_3[2];
    FUN_1300014d0(local_1c8);
    iVar16 = decode_insn(local_1c8,*puVar5);
    uVar14 = local_1b0;
    if (iVar16 != 0) {
      bVar12 = (byte)((uint)(int)local_1a7 >> 2) & 1;
      uVar24 = FUN_130009bd0(param_1,local_1b0,bVar12);
      if (((char)uVar24 != '\0') || (bVar12 = FUN_130009b30(param_1,uVar14,bVar12), bVar12 != 0)) {
        uVar24 = FUN_130009de0(param_1,local_1b0,(byte)((uint)(int)local_1a7 >> 2) & 1);
        bVar12 = (byte)uVar24;
        *puVar5 = (ulonglong)local_1ae + local_1b8;
        iVar16 = decode_insn(local_1c8);
        if ((iVar16 == 0) || (uVar23 = FUN_130014b10(local_1b0), (char)uVar23 != '\0')) {
          *puVar5 = 0xffffffffffffffff;
        }
LAB_13001ee3e:
        *puVar2 = 1;
        *pbVar3 = bVar12 ^ 1;
        return 1;
      }
      uVar14 = FUN_130009110(param_1,local_1f8,*puVar5,(ulonglong *)0x0);
      uVar24 = FUN_1300097a0(param_1,uVar14,local_1f8[0]);
      if ((char)uVar24 != '\0') {
        uVar24 = FUN_130009de0(param_1,uVar14,local_1f8[0]);
        bVar12 = (byte)uVar24;
        goto LAB_13001ee3e;
      }
    }
    goto LAB_13001f185;
  case 0x2e:
    puVar4 = (undefined4 *)*param_3;
    uVar24 = param_3[1];
    pcVar28 = (char *)param_3[2];
    *puVar4 = 0;
    if (pcVar28[1] == '\x04') {
      if (*(short *)(pcVar28 + 6) == 0x1d) goto LAB_13001f0b2;
      lVar25 = get_func(*(undefined8 *)(uVar24 + 0x10));
      if ((lVar25 != 0) && ((*(byte *)(lVar25 + 0x10) & 0x10) != 0)) {
        sVar26 = 0x1e;
        if ((*(byte *)(uVar24 + 0x21) & 4) != 0) {
          sVar26 = 0x11;
        }
        if (*(short *)(pcVar28 + 6) != sVar26) {
          return 1;
        }
        goto LAB_13001f0e4;
      }
    }
    else if (((pcVar28[1] == '\x05') && (*pcVar28 == '\x02')) &&
            (cVar10 = FUN_130014a30(*(short *)(uVar24 + 0x18)), cVar10 != '\0')) {
      lVar25 = get_func(*(undefined8 *)(uVar24 + 0x10));
      if (*(short *)(uVar24 + 0x2e) != 0x1d) {
        if ((lVar25 != 0) && ((*(byte *)(lVar25 + 0x10) & 0x10) != 0)) {
          sVar26 = 0x1e;
          if ((*(byte *)(uVar24 + 0x21) & 4) != 0) {
            sVar26 = 0x11;
          }
          if (*(short *)(uVar24 + 0x2e) == sVar26) goto LAB_13001f629;
        }
        if ((*(char *)(uVar24 + 0x51) == '\x01') && (*(short *)(uVar24 + 0x56) == 0x1d)) {
LAB_13001f0b2:
          *puVar4 = 1;
          return 1;
        }
        if ((lVar25 != 0) && ((*(byte *)(lVar25 + 0x10) & 0x10) != 0)) {
          sVar26 = 0x1e;
          if ((*(byte *)(uVar24 + 0x21) & 4) != 0) {
            sVar26 = 0x11;
          }
          if (*(short *)(uVar24 + 0x56) == sVar26) {
LAB_13001f0e4:
            *puVar4 = 0;
            return 1;
          }
        }
      }
    }
    goto LAB_13001f629;
  case 0x34:
    iVar16 = FUN_130018600(param_1,(char *)*param_3);
    uVar29 = (ulonglong)(iVar16 + 1);
    break;
  case 0x37:
    uVar29 = FUN_1300153e0(param_1,(longlong *)*param_3,(ulonglong *)param_3[1]);
    uVar29 = uVar29 & 0xff;
    break;
  case 0x3b:
    FUN_130024500(param_1,*param_3,'\0');
    uVar29 = 1;
    break;
  case 0x3c:
    *(undefined4 *)*param_3 = 0;
    uVar29 = 1;
    break;
  case 0x3f:
    invalidate_regfinder_cache(param_3[1],*param_3,(int)param_3[2]);
    goto switchD_13001e547_caseD_6;
  case 0x41:
    invalidate_regfinder_cache(param_3[1],*param_3,0);
    goto switchD_13001e547_caseD_6;
  case 0x50:
    lVar25 = get_func(*param_3);
    if (lVar25 != 0) {
      FUN_130024500(param_1,lVar25,'\x01');
      return 1;
    }
LAB_13001f629:
    uVar29 = 1;
    break;
  case 0x51:
    plVar6 = (longlong *)*param_3;
    lVar25 = FUN_130010090(param_1,param_3[1]);
    *plVar6 = lVar25;
    uVar29 = 1;
    break;
  case 0x52:
    bVar11 = FUN_1300068a0((ulonglong *)*param_3,(ulonglong *)param_3[1],param_3[2]);
    uVar29 = (ulonglong)bVar11;
    break;
  case 0x56:
    lVar25 = *(longlong *)(param_1 + 0x10);
    lVar19 = getinf_buf(1,&local_58,0x10);
    if (lVar19 == 0) {
      local_58 = '\0';
    }
    local_1e8 = (char *)0x0;
    local_1e0 = 0;
    local_1d8 = 0;
    sVar20 = strlen(&local_58);
    lVar19 = sVar20 + 1;
    pcVar21 = (char *)0x0;
    if (lVar19 != 0) {
      param_4 = 1;
      pcVar21 = (char *)qvector_reserve(&local_1e8,0,lVar19);
      local_1e8 = pcVar21;
    }
    local_1e0 = lVar19;
    memmove(pcVar21,&local_58,sVar20);
    pcVar9 = local_1e8;
    local_1e8[sVar20] = '\0';
    uVar24 = 0;
    puVar18 = *(undefined8 **)(lVar25 + 0x18);
    pcVar21 = (char *)*puVar18;
    while( true ) {
      if (pcVar21 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
          interr(0x2860);
        }
        pcVar8 = (code *)swi(3);
        uVar24 = (*pcVar8)();
        return uVar24;
      }
      if (*pcVar21 == '-') {
        pcVar21 = pcVar21 + 1;
      }
      _Str1 = "";
      if (local_1e0 != 0) {
        _Str1 = pcVar9;
      }
      iVar16 = strcmp(_Str1,pcVar21);
      if (iVar16 == 0) break;
      uVar24 = uVar24 + 1;
      pcVar21 = (char *)puVar18[uVar24];
    }
    if (pcVar9 != (char *)0x0) {
      local_1e0 = 0;
      qfree(pcVar9);
    }
    *(int *)(param_1 + 0xb8) = (int)uVar24;
    uVar24 = FUN_13001d810(uVar24 & 0xffffffff);
    setinf_flag(3,0x20,uVar24 & 0xff);
    FUN_1300070a0(param_1);
    invalidate_regfinder_cache(0xffffffffffffffff,0xffffffffffffffff,0);
switchD_13001e547_caseD_5:
    lVar25 = netnode_altval(*(undefined8 *)(param_1 + 0x98),0,0x41);
    uVar23 = node2ea(lVar25 + -1);
    *(undefined8 *)(param_1 + 0x160) = uVar23;
    uVar13 = netnode_altval(*(undefined8 *)(param_1 + 0x98),0xffffffffffffffff,0x41);
    *(undefined2 *)(param_1 + 0xbc) = uVar13;
    uVar17 = netnode_altval(*(undefined8 *)(param_1 + 0x98),0xfffffffffffffffd,0x41);
    *(undefined4 *)(param_1 + 0x104) = uVar17;
    lVar25 = netnode_altval(*(undefined8 *)(param_1 + 0x98),0xfffffffffffffffc,0x41);
    if (lVar25 == 0) {
      param_4 = 0;
      netnode_check(&local_1f0,"$ got",0);
      cVar10 = netnode_exist(&local_1f0);
      if (cVar10 != '\0') {
        lVar25 = netnode_altval(local_1f0,0,0x41);
        lVar25 = node2ea(lVar25 + -1);
        if (lVar25 != -1) {
          netnode_check(&local_58,"$ got",0,0);
          lVar25 = netnode_altval(CONCAT71(uStack_57,local_58),0xffffffffffffffff,0x41);
          netnode_supdel(CONCAT71(uStack_57,local_58),0xffffffffffffffff,0x41);
          param_4 = 8;
          local_1f0 = lVar25;
          netnode_supset(*(undefined8 *)(param_1 + 0x98),0xfffffffffffffffc,&local_1f0);
          goto LAB_13001e994;
        }
      }
      lVar25 = 0;
    }
LAB_13001e994:
    *(longlong *)(param_1 + 0x178) = lVar25;
    sVar20 = 0x41;
    iVar16 = netnode_altval(*(undefined8 *)(param_1 + 0x98));
    *(int *)(param_1 + 0x180) = iVar16 + -1;
    FUN_13001df80(param_1,'\0',sVar20,param_4);
    bVar12 = getinf(8);
    FUN_13001d360(param_1,(ulonglong)bVar12,'\0');
    *(undefined8 *)(param_1 + 0x148) = 0;
    netnode_qsupstr(*(undefined8 *)(param_1 + 0x98),param_1 + 0x140,0xffffffffffffffff,0x53);
    if (*(longlong *)(param_1 + 0x148) != 0) {
      pcVar28 = *(char **)(param_1 + 0x140);
    }
    FUN_13001da40(param_1,pcVar28);
    FUN_13001ccc0(param_1);
    FUN_13001d510(param_1);
    goto switchD_13001e547_caseD_6;
  case 0x57:
    uVar24 = *param_3;
    uVar29 = param_3[1];
    if (((char)uVar29 != '\0') && (*(char *)(param_1 + 0x184) == '\0')) {
      *(undefined1 *)(param_1 + 0x184) = 1;
      FUN_13001d250((uint *)(param_1 + 0x104));
      bVar12 = getinf(8);
      FUN_13001d360(param_1,(ulonglong)bVar12,'\x01');
    }
    split_sreg_range(uVar24 & 0xfffffffffffffffe,0x43,(char)uVar29,2);
    goto switchD_13001e547_caseD_6;
  case 0x58:
switchD_13001e547_caseD_58:
    lVar25 = get_sreg(*param_3 & 0xfffffffffffffffe,0x43);
    uVar29 = (ulonglong)(lVar25 != 0);
    break;
  case 0x5b:
    if ((longlong *)*param_3 != (longlong *)0x0) {
      FUN_130018260(param_1,(longlong *)*param_3,param_3[1]);
      return 1;
    }
LAB_13001f185:
    uVar29 = 0xffffffffffffffff;
    break;
  case 0x5e:
    FUN_130028da0(*param_3);
    goto switchD_13001e547_caseD_6;
  case 0x5f:
    netnode_check(param_1 + 0x98,"$ mips",0,1);
    goto switchD_13001e547_caseD_6;
  case 0x60:
    uVar23 = FUN_1300010e0(param_1,(longlong *)param_3[5],*param_3,(ulonglong)(byte)param_3[1],
                           param_3[2],param_3[3],(longlong)(int)param_3[4]);
    uVar29 = (ulonglong)(int)uVar23;
    break;
  case 0x62:
    uVar29 = *(ulonglong *)(param_1 + 0x270);
    break;
  case 100:
    uVar24 = param_3[1];
    sVar26 = *(short *)(uVar24 + 0x18);
    if ((((sVar26 == 0x1e) || (sVar26 == 0x1f)) || (sVar26 == 0x20)) || (sVar26 == 0x21)) {
      *(undefined4 *)*param_3 = 0;
      if (*(char *)(uVar24 + 0x79) == '\x05') {
        return 3;
      }
      cVar10 = *(char *)(uVar24 + 0x51);
    }
    else {
      if (sVar26 != 0xcc) goto switchD_13001e547_caseD_6;
      *(undefined4 *)*param_3 = 1;
      cVar10 = *(char *)(uVar24 + 0x51);
    }
    if (cVar10 == '\x05') {
      return 2;
    }
switchD_13001e547_caseD_6:
    uVar29 = 0;
  }
  return uVar29;
}

