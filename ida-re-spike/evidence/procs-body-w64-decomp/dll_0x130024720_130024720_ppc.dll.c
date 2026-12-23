// requested: 0x130024720
// resolved: FUN_130024720 @ 130024720


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

ulonglong FUN_130024720(ulonglong param_1,longlong param_2,longlong *param_3,ulonglong ***param_4)

{
  uint *puVar1;
  short sVar2;
  ulonglong *puVar3;
  undefined8 *puVar4;
  undefined4 *puVar5;
  longlong *plVar6;
  int *piVar7;
  code *pcVar8;
  char cVar9;
  bool bVar10;
  int iVar11;
  undefined4 uVar12;
  uint uVar13;
  undefined8 *puVar14;
  longlong lVar15;
  size_t sVar16;
  undefined **ppuVar17;
  char *pcVar18;
  ulonglong *puVar19;
  undefined8 uVar20;
  ulonglong uVar21;
  longlong lVar22;
  ulonglong uVar23;
  uint uVar24;
  undefined **_Str1;
  undefined ***pppuVar25;
  char *pcVar26;
  undefined1 *puVar27;
  int *piVar28;
  undefined1 auStackY_228 [32];
  undefined8 in_stack_fffffffffffffdf8;
  undefined1 in_stack_fffffffffffffe00;
  undefined **local_1e8;
  ulonglong local_1e0;
  ulonglong local_1d8;
  undefined8 local_1c8 [46];
  ulonglong local_58 [2];
  ulonglong local_48;
  
  local_48 = DAT_130067140 ^ (ulonglong)auStackY_228;
  local_1e0 = param_1;
  if (1000 < param_2) {
    if (param_2 < 0xbba) {
      if (param_2 == 0xbb9) {
        FUN_130027aa0(param_1,*param_3,'\x01',param_3[1]);
      }
      else if (param_2 < 0x7d2) {
        if (param_2 == 0x7d1) {
          FUN_130026070((longlong *)*param_3,(longlong *)param_3[1]);
          return 1;
        }
        if (param_2 == 0x3e9) {
          plVar6 = (longlong *)*param_3;
          lVar22 = FUN_13001be40(param_3[1]);
          *plVar6 = lVar22;
          return 1;
        }
        if (param_2 == 0x3ef) {
          uVar21 = FUN_13001cc30(param_1,*param_3,param_3[1],*(uint *)(param_3 + 2),
                                 CONCAT44((int)((ulonglong)in_stack_fffffffffffffdf8 >> 0x20),
                                          (int)param_3[3]),(undefined *)param_3[4],param_3[5]);
          return uVar21 & 0xff;
        }
      }
      else {
        switch(param_2) {
        case 0x7d4:
          piVar7 = (int *)*param_3;
          uVar13 = *(uint *)(param_3 + 1);
          if ((uVar13 == 0x70) || (uVar13 == 0x40)) {
            FUN_130016250(param_1,piVar7);
            return 1;
          }
          if ((uVar13 - 0x80 & 0xffffffef) == 0) {
            *piVar7 = 0;
            if (*(longlong *)(piVar7 + 2) != 0) {
              piVar7[4] = 0;
              piVar7[5] = 0;
              qfree();
              piVar7[2] = 0;
              piVar7[3] = 0;
              piVar7[6] = 0;
              piVar7[7] = 0;
            }
            if (*(longlong *)(piVar7 + 8) != 0) {
              piVar7[10] = 0;
              piVar7[0xb] = 0;
              qfree();
              piVar7[8] = 0;
              piVar7[9] = 0;
              piVar7[0xc] = 0;
              piVar7[0xd] = 0;
            }
            piVar7[1] = piVar7[4];
            if ((*piVar7 == 2) || ((*piVar7 - 4U & 0xfffffffd) == 0)) {
              piVar7[1] = piVar7[4] + piVar7[10];
              return 1;
            }
            goto LAB_130025675;
          }
          if (uVar13 < 0x11) {
            uVar13 = getinf(99);
          }
          if (uVar13 == 0xb0) {
            uVar21 = getinf(0x58);
            if (0x397 < uVar21) {
LAB_13002557e:
              *piVar7 = 2;
              piVar28 = &DAT_13005d9f0;
              if (*(longlong *)(piVar7 + 2) != 0) {
                piVar7[4] = 0;
                piVar7[5] = 0;
                qfree();
                piVar7[2] = 0;
                piVar7[3] = 0;
                piVar7[6] = 0;
                piVar7[7] = 0;
              }
              do {
                iVar11 = *piVar28;
                piVar28 = piVar28 + 1;
                if (*(ulonglong *)(piVar7 + 6) < *(longlong *)(piVar7 + 4) + 1U) {
                  uVar20 = qvector_reserve(piVar7 + 2,*(undefined8 *)(piVar7 + 2),
                                           *(longlong *)(piVar7 + 4) + 1U,4);
                  *(undefined8 *)(piVar7 + 2) = uVar20;
                }
                *(int *)(*(longlong *)(piVar7 + 2) + *(longlong *)(piVar7 + 4) * 4) = iVar11;
                *(longlong *)(piVar7 + 4) = *(longlong *)(piVar7 + 4) + 1;
              } while (*piVar28 != -1);
              piVar28 = &DAT_13005da28;
              if (*(longlong *)(piVar7 + 8) != 0) {
                piVar7[10] = 0;
                piVar7[0xb] = 0;
                qfree();
                piVar7[8] = 0;
                piVar7[9] = 0;
                piVar7[0xc] = 0;
                piVar7[0xd] = 0;
              }
              do {
                iVar11 = *piVar28;
                piVar28 = piVar28 + 1;
                if (*(ulonglong *)(piVar7 + 0xc) < *(longlong *)(piVar7 + 10) + 1U) {
                  uVar20 = qvector_reserve(piVar7 + 8,*(undefined8 *)(piVar7 + 8),
                                           *(longlong *)(piVar7 + 10) + 1U,4);
                  *(undefined8 *)(piVar7 + 8) = uVar20;
                }
                *(int *)(*(longlong *)(piVar7 + 8) + *(longlong *)(piVar7 + 10) * 4) = iVar11;
                *(longlong *)(piVar7 + 10) = *(longlong *)(piVar7 + 10) + 1;
              } while (*piVar28 != -1);
              piVar7[1] = piVar7[4];
              if ((*piVar7 == 2) || ((*piVar7 - 4U & 0xfffffffd) == 0)) {
                piVar7[1] = piVar7[4] + piVar7[10];
              }
              goto LAB_130025675;
            }
            cVar9 = getinf_flag(3,4);
            if (cVar9 != '\0') {
              netnode_check(local_58,"$ golang",0,0);
              uVar13 = netnode_altval(local_58[0],0,0x41);
              if (0x74 < uVar13) {
                lVar22 = get_ph();
                if ((*(int *)(lVar22 + 4) == 0) ||
                   (((uVar24 = *(int *)(lVar22 + 4) - 0xd, uVar24 < 0x3c &&
                     ((0x800000000000005U >> ((ulonglong)uVar24 & 0x3f) & 1) != 0)) &&
                    (0x75 < uVar13)))) goto LAB_13002557e;
              }
            }
          }
          break;
        case 0x7d8:
          bVar10 = FUN_130012250(param_1,(undefined4 *)*param_3,(ulonglong *)param_3[1],
                                 (ulonglong)*(uint *)(param_3 + 2));
          return (ulonglong)bVar10 * 2 - 1;
        case 0x7d9:
          uVar21 = FUN_1300115b0(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
          return (uVar21 & 0xff) * 2 - 1;
        case 0x7db:
          uVar21 = FUN_13001bd20((int *)*param_3,(char *)param_3[1],(int)param_3[2]);
          return (uVar21 & 0xff) * 2 - 1;
        case 0x7dc:
          uVar21 = FUN_13001d0a0(param_1,(longlong *)*param_3,(longlong *)param_3[1]);
          return (uVar21 & 0xff) + 1;
        case 0x7df:
          puVar5 = (undefined4 *)*param_3;
          local_1e8 = (undefined **)0x0;
          local_1e0 = 0;
          local_1d8 = 0;
          uVar21 = FUN_13001fdc0(param_1,param_3[1],(longlong *)param_3[2],(longlong)&local_1e8);
          *puVar5 = (int)uVar21;
          if (local_1e8 != (undefined **)0x0) {
            local_1e0 = 0;
            qfree();
          }
          return 1;
        case 0x7e0:
          FUN_13001fd90(param_1);
          return 1;
        case 0x7e2:
          plVar6 = (longlong *)*param_3;
          pcVar18 = (char *)param_3[1];
          if ((char)param_3[2] != '\0') {
            FUN_1300232e0(plVar6);
            if (*pcVar18 != '_') {
              FUN_130022cd0(plVar6,0x5f);
            }
            sVar16 = strlen(pcVar18);
            FUN_130020850(plVar6,pcVar18,sVar16);
            return 1;
          }
          cVar9 = *pcVar18;
          if ((cVar9 == '_') || (cVar9 == '.')) {
            pcVar18 = pcVar18 + 1;
            cVar9 = *pcVar18;
          }
          if (cVar9 != '\0') {
            if ((pcVar18 == (char *)0x0) || (sVar16 = strlen(pcVar18), sVar16 == 0)) {
              plVar6[1] = 0;
              return 1;
            }
            FUN_130010970(plVar6,pcVar18,sVar16);
            return 1;
          }
          goto LAB_130025396;
        case 0x7e4:
          lVar22 = *param_3;
          lVar15 = param_3[1];
          uVar20 = FUN_13001ce60(param_1,(int)lVar15);
          *(longlong *)(lVar22 + 8) = (longlong)(int)uVar20;
          *(longlong *)(lVar22 + 0x18) = (longlong)(int)uVar20;
          uVar20 = FUN_13001dbc0(param_1,(int)lVar15);
          *(longlong *)(lVar22 + 0x10) = (longlong)(int)uVar20;
          return 1;
        }
      }
      goto switchD_130024796_caseD_6;
    }
    switch(param_2) {
    case 0xbba:
      goto switchD_130024796_caseD_57;
    case 0xbbb:
      cVar9 = FUN_13002b280(*param_3,param_1,param_3[1]);
      if (cVar9 != '\0') {
        return 1;
      }
      break;
    case 0xbbc:
      FUN_13002b310(param_3[1],param_1,*param_3);
      return 1;
    case 0xbbd:
      goto switchD_130024796_caseD_58;
    case 0xbbe:
      FUN_1300279c0(param_1,*param_3,'\x01');
      break;
    case 0xbbf:
      puVar14 = (undefined8 *)*param_3;
      uVar20 = *(undefined8 *)(param_1 + 0x1b0);
      goto LAB_13002578b;
    case 0xbc0:
      puVar14 = (undefined8 *)*param_3;
      uVar20 = *(undefined8 *)(param_1 + 0x1a8);
LAB_13002578b:
      *puVar14 = uVar20;
      break;
    case 0xbc1:
      bVar10 = FUN_1300169b0(*param_3);
      return (ulonglong)bVar10 * 2 - 1;
    case 0xbc2:
      lVar22 = *param_3;
      uVar21 = param_3[1];
      local_58[0] = *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10) & uVar21;
      netnode_supset(*(undefined8 *)(param_1 + 0x78),lVar22,local_58,8);
      if (((uVar21 != 0xffffffffffffffff) && (1 < uVar21 + 3)) &&
         (puVar14 = (undefined8 *)get_func(lVar22), puVar14 != (undefined8 *)0x0)) {
        invalidate_regfinder_cache(*puVar14,0xffffffffffffffff,0);
        auto_mark_range(*puVar14,puVar14[1],0x28);
      }
      break;
    case 0xbc3:
      if (*(char *)(param_1 + 0x22c) == '\0') {
        return 0xffffffffffffffff;
      }
      return 1;
    case 0xbc4:
      if (*(uint *)(param_1 + 0x120) != 0) {
        return (ulonglong)*(uint *)(param_1 + 0x120);
      }
      if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
        interr(0x280c);
      }
      pcVar8 = (code *)swi(3);
      uVar21 = (*pcVar8)();
      return uVar21;
    case 0xbc5:
      puVar19 = (ulonglong *)*param_3;
      uVar23 = netnode_altval(*(undefined8 *)(param_1 + 0x78),param_3[1],0x347);
      uVar21 = uVar23;
      if ((*(int *)(*(longlong *)(param_1 + 0x20) + 0x18) != 8) &&
         (uVar21 = (longlong)(int)uVar23, (ulonglong)(longlong)(int)uVar23 < 0xfffffffffffffffd)) {
        uVar21 = uVar23;
      }
      if (uVar21 + 3 < 2) {
        uVar21 = 0xffffffffffffffff;
      }
      *puVar19 = uVar21;
      break;
    case 0xbc6:
      FUN_13002b390(param_3[2],(longlong *)*param_3);
      return 1;
    case 0xbc7:
      uVar20 = FUN_13002ad50(*param_3,(longlong *)param_3[1]);
      return (ulonglong)((char)uVar20 != '\0');
    case 0xbc8:
      return (ulonglong)*(uint *)(param_1 + 0x1cc);
    }
    goto switchD_130024796_caseD_6;
  }
  if (param_2 == 1000) {
    puVar19 = (ulonglong *)*param_3;
    uVar21 = FUN_13001d5a0(param_1,param_3[1],(ulonglong)*(uint *)(param_3 + 2),
                           (undefined *)param_3[3],param_3[4]);
    *puVar19 = uVar21;
    return 1;
  }
  switch(param_2) {
  case 0:
    setinf_flag(3,0x20,1);
    netnode_check(param_1 + 0x78,"$ toc",0,1);
    *(ulonglong *)(param_1 + 0x100) = param_1;
    *(undefined ***)(param_1 + 0x108) = &PTR_DAT_13005dbc0;
    *(undefined8 *)(param_1 + 0x110) = 7;
    *(undefined **)(param_1 + 0x118) = &DAT_13005da5c;
    *(undefined4 *)(param_1 + 0x120) = 0;
    *(undefined8 *)(param_1 + 0x128) = 0;
    *(undefined1 *)(param_1 + 0x130) = 0;
    if (*(longlong *)(param_1 + 0x138) != 0) {
      *(undefined8 *)(param_1 + 0x140) = 0;
      qfree();
      *(undefined8 *)(param_1 + 0x138) = 0;
      *(undefined8 *)(param_1 + 0x148) = 0;
    }
    puVar14 = FUN_13002c5d0(param_1);
    *(undefined8 **)(param_1 + 0x150) = puVar14;
    FUN_13002c3f0(param_1);
    hook_event_listener(3,param_1 + 0xe8,&LPH,0);
    uVar21 = getinf(0x37);
    setinf(0x37,uVar21 | 0x10);
    goto switchD_130024796_caseD_6;
  case 1:
    FUN_13002c460(param_1);
    FUN_130023320((longlong *)(param_1 + 0xa0));
    FUN_130023320((longlong *)(param_1 + 0x178));
    FUN_130023320((longlong *)(param_1 + 400));
    unhook_event_listener(3,param_1 + 0xe8);
    clr_module_data(DAT_1300672bc);
    FUN_13002eaa0(*(undefined8 **)(param_1 + 0x150));
    goto switchD_130024796_caseD_6;
  case 2:
    if ((char)param_3[1] == '\0') {
      setinf_flag(3,0x20,CONCAT71(0x1300000,(int)*param_3 == 0));
    }
    goto switchD_130024796_caseD_6;
  case 3:
    ppuVar17 = &PTR_DAT_13005cf60;
    if ((int)*param_3 == 0) {
      ppuVar17 = &PTR_DAT_13005bde0;
    }
    *(undefined ***)(*(longlong *)(param_1 + 0x10) + 0x38) = ppuVar17;
    goto switchD_130024796_caseD_6;
  case 4:
    FUN_130022f00(*param_3,*(longlong *)(param_1 + 0x10),0,param_4);
    set_target_assembler(1);
    uVar12 = FUN_130023210();
    if ((char)uVar12 == '\0') {
      FUN_130010970((longlong *)(param_1 + 0x88),&DAT_13005fdac,3);
      puVar27 = &DAT_13004416d;
      if (*(longlong *)(param_1 + 0x90) != 0) {
        puVar27 = *(undefined1 **)(param_1 + 0x88);
      }
      netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar27,0);
      FUN_130022d50((longlong *)(param_1 + 0x80),0);
    }
    else {
      FUN_1300270a0(param_1,7);
      uVar20 = 0xffffffffffffffff;
      pcVar18 = "both VLE and 32-bit";
      pcVar26 = "32-bit ISA only";
      iVar11 = FUN_130023130("VLE only","32-bit ISA only","both VLE and 32-bit",0xffffffff,
                             &DAT_13005e900,in_stack_fffffffffffffe00);
      if (iVar11 == -1) {
        FUN_130023bb0("Please use Alt-G to mark blocks of VLE code (set vle=1).",pcVar26,pcVar18,
                      uVar20);
      }
      else {
        for (lVar22 = get_first_seg(); lVar22 != 0;
            lVar22 = get_next_seg(*(undefined8 *)(lVar22 + 8))) {
          pcVar18 = (char *)(ulonglong)(iVar11 == 1);
          set_default_sreg_value(lVar22,0x20);
        }
        FUN_130023bb0("All currently loaded segments have been set to vle=%d.\nYou can still override this manually using Alt-G."
                      ,(char *)(ulonglong)(iVar11 == 1),pcVar18,uVar20);
      }
    }
    *(ushort *)(param_1 + 0x1d8) = *(ushort *)(param_1 + 0x1d8) | 0x8000;
    setinf(0x42);
    FUN_130026590(param_1,'\0');
    FUN_130026f00(param_1);
    goto switchD_130024796_caseD_6;
  case 5:
    local_1e8 = (undefined **)0x0;
    local_1e0 = 0;
    local_1d8 = 0;
    param_4 = (ulonglong ***)0x53;
    uVar20 = 0;
    pppuVar25 = &local_1e8;
    lVar22 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8));
    if (-1 < lVar22) {
      ppuVar17 = (undefined **)&DAT_13004416d;
      if (local_1e0 != 0) {
        ppuVar17 = local_1e8;
      }
      param_4 = (ulonglong ***)0x0;
      netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,ppuVar17);
      pppuVar25 = (undefined ***)0x0;
      uVar20 = 0x53;
      netnode_supdel(**(undefined8 **)(param_1 + 0xd8));
    }
    if (local_1e8 != (undefined **)0x0) {
      local_1e0 = 0;
      qfree();
    }
    goto LAB_130024a86;
  default:
    goto switchD_130024796_caseD_6;
  case 8:
    plVar6 = (longlong *)param_3[3];
    lVar22 = FUN_1300274b0(param_1,(char *)*param_3,(ulonglong)*(uint *)(param_3 + 1),
                           (ulonglong *)param_3[2],(char)param_3[4]);
    if (lVar22 == 0) goto LAB_130025675;
    if (plVar6 != (longlong *)0x0) {
      *plVar6 = lVar22;
      return 0xffffffffffffffff;
    }
    goto LAB_130025396;
  case 9:
    local_1e8 = &PTR_FUN_13005f0c0;
    local_1d8 = local_1d8 & 0xffffffffffffff00;
    uVar20 = FUN_130026ae0(&local_1e8,(char *)*param_3,';');
    if ((char)uVar20 == '\0') goto LAB_130025396;
    local_58[0] = (ulonglong)*(uint *)(param_1 + 0x1cc);
    netnode_supset(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffc,local_58,8);
    goto switchD_130024796_caseD_6;
  case 10:
    iVar11 = FUN_130008b40(param_1,(longlong *)*param_3);
    uVar21 = (ulonglong)iVar11;
    break;
  case 0xb:
    uVar20 = FUN_13001c370(param_1,(ulonglong ****)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    uVar21 = 0xffffffffffffffff;
    if ((int)uVar20 != 0) {
      uVar21 = 1;
    }
    break;
  case 0xc:
    FUN_130020cc0(param_1,(longlong *)*param_3);
    uVar21 = 1;
    break;
  case 0xd:
    _guard_check_icall();
    uVar21 = 1;
    break;
  case 0xe:
    FUN_1300224c0(param_1,(longlong *)*param_3,param_3[1]);
    uVar21 = 1;
    break;
  case 0xf:
    _guard_check_icall();
    uVar21 = 1;
    break;
  case 0x10:
    FUN_1300208f0(param_1,(longlong *)*param_3);
    uVar21 = 1;
    break;
  case 0x11:
    thunk_FUN_130021020((longlong *)*param_3);
    uVar21 = 1;
    break;
  case 0x12:
    thunk_FUN_130021910((longlong *)*param_3);
    uVar21 = 1;
    break;
  case 0x13:
    uVar21 = thunk_FUN_130021320((longlong *)*param_3,(char *)param_3[1],&IMAGE_DOS_HEADER_130000000
                                 ,param_4);
    uVar21 = (uVar21 & 0xff) * 2 - 1;
    break;
  case 0x14:
    FUN_130022320(param_1,(longlong *)*param_3,(char)param_3[1]);
    uVar21 = 1;
    break;
  case 0x15:
    plVar6 = (longlong *)*param_3;
    uVar13 = FUN_130021c70(param_1,plVar6,'\0');
    FUN_130021a40(plVar6,uVar13);
    goto switchD_130024796_caseD_6;
  case 0x16:
    FUN_130022370(param_1,(longlong *)*param_3,(char)param_3[1]);
    uVar21 = 1;
    break;
  case 0x1c:
    lVar22 = *param_3;
    netnode_supdel(*(undefined8 *)(param_1 + 0x78),lVar22,0x141);
    netnode_supdel(*(undefined8 *)(param_1 + 0x68),lVar22,0x100);
    uVar21 = 1;
    break;
  case 0x21:
    uVar21 = FUN_130016740(*param_3);
    uVar21 = (uVar21 & 0xff) * 2 - 1;
    break;
  case 0x22:
    uVar21 = 0xffffffffffffffff;
    if ((*(byte *)(*param_3 + 0x1c) & 8) != 0) {
      uVar21 = 1;
    }
    break;
  case 0x23:
    uVar21 = FUN_1300189c0(param_1,*param_3);
    uVar21 = (uVar21 & 0xff) * 2 - 1;
    break;
  case 0x24:
    uVar21 = FUN_13001d250(param_1,*param_3);
    uVar21 = (ulonglong)(int)uVar21;
    break;
  case 0x25:
    uVar21 = FUN_1300189c0(param_1,*param_3);
    cVar9 = (char)uVar21;
    goto joined_r0x000130024dee;
  case 0x26:
    if (((*(uint *)(*param_3 + 0x1c) & 0x300) != 0) || (*(short *)(*param_3 + 0x18) == 0x822)) {
      return 2;
    }
    goto switchD_130024796_caseD_6;
  case 0x29:
    uVar20 = FUN_13001bf10(param_1,(longlong *)*param_3,(longlong *)param_3[1],param_3[2],
                           (uint *)param_3[3]);
    uVar21 = (ulonglong)(int)uVar20;
    break;
  case 0x2a:
    uVar20 = FUN_13001c210(param_1,*param_3,(uint *)param_3[1]);
    uVar21 = (ulonglong)(int)uVar20;
    break;
  case 0x2b:
    lVar22 = *param_3;
    FUN_130005e30(local_1c8);
    iVar11 = decode_insn(local_1c8,lVar22);
    if (0 < iVar11) {
      uVar21 = FUN_13001cf00(param_1,(longlong)local_1c8);
      return (longlong)(int)uVar21;
    }
    goto switchD_130024796_caseD_6;
  case 0x2e:
    puVar5 = (undefined4 *)*param_3;
    lVar22 = param_3[1];
    pcVar18 = (char *)param_3[2];
    *puVar5 = 0;
    if (pcVar18[1] == '\x04') {
      if (*(short *)(pcVar18 + 6) != 1) {
        return 1;
      }
    }
    else if (((((pcVar18[1] != '\x05') || (*pcVar18 != '\x02')) ||
              ((*(short *)(lVar22 + 0x18) != 4 && (*(short *)(lVar22 + 0x18) != 5)))) ||
             ((*(char *)(lVar22 + 0x29) == '\x01' && (*(short *)(lVar22 + 0x2e) == 1)))) ||
            ((*(char *)(lVar22 + 0x51) != '\x01' || (*(short *)(lVar22 + 0x56) != 1))))
    goto LAB_130025675;
    *puVar5 = 1;
    uVar21 = 1;
    break;
  case 0x31:
    sVar2 = *(short *)param_3[3];
    if (sVar2 == 1) {
LAB_130024f43:
      puVar1 = (uint *)(*param_3 + 0x18);
      *puVar1 = *puVar1 | 0x80;
      return 1;
    }
    if (sVar2 == 4) {
      if ((*(byte *)((short *)param_3[3] + 2) & 1) != 0) {
        puVar1 = (uint *)(*param_3 + 0x18);
        *puVar1 = *puVar1 | 0x200;
        return 1;
      }
    }
    else if (((sVar2 == 7) || (sVar2 == 9)) || (sVar2 == *(short *)(param_1 + 0x218)))
    goto LAB_130024f43;
    goto LAB_130025675;
  case 0x37:
    puVar3 = (ulonglong *)*param_3;
    puVar14 = (undefined8 *)param_3[1];
    puVar4 = (undefined8 *)param_3[2];
    puVar19 = (ulonglong *)(param_1 + 0x158);
    if (*puVar3 != *puVar19) {
      uVar21 = puVar3[1];
      *puVar19 = *puVar3;
      *(ulonglong *)(param_1 + 0x160) = uVar21;
      uVar20 = FUN_130018ff0(param_1,puVar19,(ulonglong *)(param_1 + 0x168),
                             (ulonglong *)(param_1 + 0x170));
      if ((char)uVar20 == '\0') {
        *puVar19 = 0xffffffffffffffff;
      }
    }
    if (*puVar19 != 0xffffffffffffffff) {
      *puVar14 = *(undefined8 *)(param_1 + 0x168);
      *puVar4 = *(undefined8 *)(param_1 + 0x170);
      return 1;
    }
    goto switchD_130024796_caseD_6;
  case 0x3b:
    FUN_13002ab80(param_1,(ulonglong *)*param_3);
    uVar21 = 1;
    break;
  case 0x3c:
    *(undefined4 *)*param_3 = 0;
    uVar21 = 1;
    break;
  case 0x3f:
    invalidate_regfinder_cache(param_3[1],*param_3,(int)param_3[2]);
    goto switchD_130024796_caseD_6;
  case 0x41:
    invalidate_regfinder_cache(param_3[1],*param_3,0);
    goto switchD_130024796_caseD_6;
  case 0x43:
    uVar20 = FUN_13001f8f0(param_1,param_3[1]);
    cVar9 = (char)uVar20;
joined_r0x000130024dee:
    if (cVar9 != '\0') goto LAB_130025675;
    goto switchD_130024796_caseD_6;
  case 0x50:
    puVar19 = (ulonglong *)get_func(*param_3);
    if (puVar19 != (ulonglong *)0x0) {
      FUN_13002ab80(param_1,puVar19);
      return 1;
    }
LAB_130025675:
    uVar21 = 1;
    break;
  case 0x51:
    plVar6 = (longlong *)*param_3;
    lVar22 = FUN_1300124f0(param_1,param_3[1]);
    *plVar6 = lVar22;
    uVar21 = 1;
    break;
  case 0x52:
    bVar10 = FUN_130008100((ulonglong *)*param_3,(ulonglong *)param_3[1],param_3[2]);
    uVar21 = (ulonglong)bVar10;
    break;
  case 0x53:
    uVar21 = FUN_13002e5e0(param_1,(longlong *)*param_3,*(ulonglong *)(param_3[1] + 0x10),
                           *(uint *)(param_3 + 2),0);
    uVar21 = (uVar21 & 0xff) * 2 - 1;
    break;
  case 0x54:
    plVar6 = (longlong *)*param_3;
    lVar22 = param_3[1];
    uVar13 = *(uint *)(param_3 + 2);
    if ((uVar13 < 6) && (lVar15 = get_func(*(undefined8 *)(lVar22 + 0x10)), lVar15 != 0)) {
      uVar21 = FUN_13002e550(param_1,plVar6,lVar15,lVar22,
                             (undefined8 *)(lVar22 + ((longlong)(int)uVar13 + 1) * 0x28));
      return (uVar21 & 0xff) * 2 - 1;
    }
LAB_130025396:
    uVar21 = 0xffffffffffffffff;
    break;
  case 0x56:
    lVar22 = *(longlong *)(param_1 + 0x10);
    lVar15 = getinf_buf(1,local_58,0x10);
    if (lVar15 == 0) {
      local_58[0] = local_58[0] & 0xffffffffffffff00;
    }
    local_1e8 = (undefined **)0x0;
    local_1e0 = 0;
    local_1d8 = 0;
    sVar16 = strlen((char *)local_58);
    lVar15 = sVar16 + 1;
    ppuVar17 = (undefined **)0x0;
    if (lVar15 != 0) {
      param_4 = (ulonglong ***)0x1;
      ppuVar17 = (undefined **)qvector_reserve(&local_1e8,0,lVar15);
      local_1e8 = ppuVar17;
    }
    local_1e0 = lVar15;
    memmove(ppuVar17,local_58,sVar16);
    uVar21 = local_1e0;
    ppuVar17 = local_1e8;
    *(char *)((longlong)local_1e8 + sVar16) = '\0';
    lVar15 = 0;
    puVar14 = *(undefined8 **)(lVar22 + 0x18);
    pcVar18 = (char *)*puVar14;
    while( true ) {
      if (pcVar18 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
          interr(0x2860);
        }
        pcVar8 = (code *)swi(3);
        uVar21 = (*pcVar8)();
        return uVar21;
      }
      if (*pcVar18 == '-') {
        pcVar18 = pcVar18 + 1;
      }
      _Str1 = (undefined **)&DAT_13004416d;
      if (uVar21 != 0) {
        _Str1 = ppuVar17;
      }
      iVar11 = strcmp((char *)_Str1,pcVar18);
      if (iVar11 == 0) break;
      lVar15 = lVar15 + 1;
      pcVar18 = (char *)puVar14[lVar15];
    }
    if (ppuVar17 != (undefined **)0x0) {
      local_1e0 = 0;
      qfree(ppuVar17);
    }
    setinf_flag(3,0x20);
    uVar20 = 0;
    pppuVar25 = (undefined ***)0xffffffffffffffff;
    invalidate_regfinder_cache(0xffffffffffffffff);
LAB_130024a86:
    FUN_130023f80(param_1,pppuVar25,uVar20,param_4);
    FUN_130026590(param_1,'\0');
    cVar9 = getinf(0x42);
    if (cVar9 == '\0') {
      setinf(0x42,*(undefined1 *)(*(longlong *)(param_1 + 0x10) + 0x78));
    }
    FUN_130027020(param_1);
    goto switchD_130024796_caseD_6;
  case 0x57:
switchD_130024796_caseD_57:
    lVar22 = param_3[1];
    split_sreg_range(*param_3,0x20,(char)lVar22,4);
    if ((char)lVar22 == '\x01') {
      local_1e8 = &PTR_FUN_13005f0c0;
      local_1d8 = local_1d8 & 0xffffffffffffff00;
      FUN_130026ae0(&local_1e8,"vle",';');
    }
    goto switchD_130024796_caseD_6;
  case 0x58:
switchD_130024796_caseD_58:
    lVar22 = get_sreg(*param_3,0x20);
    uVar21 = (ulonglong)(lVar22 == 1);
    break;
  case 0x5e:
    FUN_130030a00(*param_3);
    goto switchD_130024796_caseD_6;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ toc",0,1);
    goto switchD_130024796_caseD_6;
  case 0x60:
    uVar20 = FUN_1300311a0(param_1,(longlong *)param_3[5],*param_3,(char)param_3[1],param_3[2],
                           (ulonglong *)param_3[3],(longlong)(int)param_3[4]);
    uVar21 = (ulonglong)(int)uVar20;
    break;
  case 0x62:
    uVar21 = *(ulonglong *)(param_1 + 0x150);
    break;
  case 99:
    FUN_130020be0((longlong *)*param_3,param_3[1],param_3[2]);
    uVar21 = 1;
    break;
  case 100:
    lVar22 = param_3[1];
    if ((*(short *)(lVar22 + 0x18) == 4) || (*(short *)(lVar22 + 0x18) == 5)) {
      *(undefined4 *)*param_3 = 0;
      if (*(char *)(lVar22 + 0x79) == '\x05') {
        return 3;
      }
      if (*(char *)(lVar22 + 0x51) == '\x05') {
        return 2;
      }
    }
switchD_130024796_caseD_6:
    uVar21 = 0;
  }
  return uVar21;
}

