// requested: 0x130024870
// resolved: FUN_130024870 @ 130024870


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Type propagation algorithm not settling */

ulonglong FUN_130024870(ulonglong param_1,ulonglong param_2,ulonglong *param_3,uint *param_4)

{
  uint *puVar1;
  longlong *plVar2;
  undefined4 *puVar3;
  ulonglong *puVar4;
  int *piVar5;
  longlong *plVar6;
  undefined2 *puVar7;
  char cVar8;
  bool bVar9;
  byte bVar10;
  undefined2 uVar11;
  short sVar12;
  uint uVar13;
  int iVar14;
  longlong lVar15;
  size_t sVar16;
  char *pcVar17;
  IMAGE_DOS_HEADER *pIVar18;
  size_t sVar19;
  ulonglong uVar20;
  ulonglong uVar21;
  undefined6 extraout_var_00;
  undefined7 extraout_var;
  undefined8 *puVar22;
  ulonglong uVar23;
  undefined8 uVar24;
  longlong lVar25;
  longlong lVar26;
  undefined4 uVar27;
  ulonglong uVar28;
  undefined **ppuVar29;
  int *piVar30;
  undefined1 uVar31;
  uint uVar32;
  IMAGE_DOS_HEADER *pIVar33;
  undefined8 uVar34;
  byte *pbVar35;
  undefined1 auStackY_228 [32];
  undefined8 in_stack_fffffffffffffdf8;
  longlong local_1e0;
  undefined2 local_1d8;
  char *local_1d0;
  ulonglong uStack_1c8;
  undefined8 local_1c0;
  undefined8 local_1a8 [46];
  ulonglong local_38;
  
  local_38 = DAT_130078d00 ^ (ulonglong)auStackY_228;
  uVar23 = 0;
  uVar27 = 0;
  if (1000 < (longlong)param_2) {
    if ((longlong)param_2 < 0x7d2) {
      if (param_2 == 0x7d1) {
        FUN_130023250(param_1,(longlong *)*param_3,(longlong *)param_3[1]);
        return 1;
      }
      switch(param_2) {
      case 0x3e9:
        plVar2 = (longlong *)*param_3;
        lVar25 = FUN_130008310(param_3[1]);
        *plVar2 = lVar25;
        return 1;
      case 0x3ea:
        uVar23 = FUN_130007e60(param_1,(ulonglong *)*param_3,(longlong *)param_3[1],(char)param_3[2]
                              );
        return (longlong)(int)uVar23;
      case 0x3eb:
        puVar22 = (undefined8 *)*param_3;
        uVar24 = FUN_130008780(param_3[1]);
        *puVar22 = uVar24;
        return 1;
      case 0x3ec:
        piVar5 = (int *)*param_3;
        iVar14 = FUN_130008730(param_3[1]);
        *piVar5 = iVar14;
        return 1;
      case 0x3ef:
        uVar23 = FUN_130008a50(param_1,(undefined1 *)*param_3,param_3[1],(uint)param_3[2],
                               CONCAT44((int)((ulonglong)in_stack_fffffffffffffdf8 >> 0x20),
                                        (int)param_3[3]),param_3[4],param_3[5]);
        return uVar23 & 0xff;
      case 0x3f0:
        uVar23 = FUN_1300092f0(param_1,(undefined8 *)*param_3,(int *)param_3[1],(byte *)param_3[2]);
        return (uVar23 & 0xff) * 2 - 1;
      case 0x3f1:
        uVar23 = FUN_130009e70(param_1,(longlong *)*param_3,(ulonglong)(uint)param_3[1],
                               (undefined *)param_3[2],param_3[3]);
        return (uVar23 & 0xff) * 2 - 1;
      }
      goto switchD_1300248e8_caseD_3;
    }
    if ((longlong)param_2 < 0xbb9) {
      if (param_2 == 3000) {
        uVar23 = *param_3 & 0xfffffffffffffffe;
        uVar24 = FUN_1300302c0(uVar23);
        if ((char)uVar24 == '\0') {
          uVar31 = 1;
          goto LAB_1300252e0;
        }
      }
      else {
        pIVar33 = &IMAGE_DOS_HEADER_130000000;
        switch(param_2) {
        case 0x7d4:
          lVar25 = FUN_13004f260(param_1,(uint *)*param_3,(uint)param_3[1]);
          cVar8 = (char)lVar25;
          goto joined_r0x000130025d29;
        case 0x7d5:
          iVar14 = FUN_13004f720(param_1,(longlong *)*param_3,(longlong *)param_3[1],
                                 (int *)param_3[2],(char)param_3[3]);
          return (longlong)iVar14;
        case 0x7d8:
          bVar9 = FUN_13004eaf0(param_1,(int *)*param_3,(undefined8 *)param_3[1],
                                (ulonglong)(uint)param_3[2]);
          return (ulonglong)bVar9 * 2 - 1;
        case 0x7d9:
          plVar2 = (longlong *)*param_3;
          bVar9 = FUN_130024560((longlong)plVar2);
          if (!bVar9) {
            bVar10 = FUN_13004eae0(param_1,plVar2,pIVar33,param_4);
            return (ulonglong)bVar10 * 2 - 1;
          }
          break;
        case 0x7da:
          bVar10 = FUN_13004ef20(param_1,(longlong *)*param_3,param_3[1],(ulonglong)(uint)param_3[3]
                                );
          return (ulonglong)bVar10 * 2 - 1;
        case 0x7db:
          pcVar17 = (char *)param_3[1];
          if ((pcVar17 != (char *)0x0) && (*pcVar17 == '\0')) {
            pcVar17 = (char *)0x0;
          }
          uVar23 = FUN_13004beb0(param_1,(int *)*param_3,(undefined8 *)pcVar17,(uint)param_3[2]);
          return (uVar23 & 0xff) * 2 - 1;
        case 0x7dc:
          plVar2 = (longlong *)*param_3;
          plVar6 = (longlong *)param_3[1];
          bVar9 = FUN_130024560((longlong)plVar6);
          if (!bVar9) {
            FUN_13004db90(param_1,plVar2,plVar6);
            return 1;
          }
          break;
        case 0x7df:
          puVar3 = (undefined4 *)*param_3;
          uVar23 = FUN_130051290(param_1,param_3[1],(longlong *)param_3[2]);
          *puVar3 = (int)uVar23;
          return 1;
        case 0x7e0:
          FUN_130051260(param_1);
          return 1;
        case 0x7e3:
          goto switchD_130025b10_caseD_7e3;
        case 0x7e4:
          uVar28 = *param_3;
          if (((int)param_3[1] == 0xb0) || ((int)param_3[1] == 0x100)) {
            uVar23 = FUN_1300135c0();
            uVar23 = (uVar23 & 0xff) * 4 + 4;
          }
          *(ulonglong *)(uVar28 + 8) = uVar23;
          return 1;
        }
      }
      goto switchD_1300248e8_caseD_3;
    }
    switch(param_2) {
    case 0xbb9:
      uVar23 = *param_3 & 0xfffffffffffffffe;
      uVar24 = FUN_1300302c0(uVar23);
      if ((char)uVar24 == '\0') {
        uVar31 = 0;
LAB_1300252e0:
        split_sreg_range(uVar23,0x14,uVar31,4);
      }
      break;
    case 0xbba:
      goto switchD_1300248e8_caseD_58;
    case 0xbbb:
      cVar8 = FUN_130035b40((longlong *)*param_3,param_1,param_3[1]);
      goto joined_r0x000130025d29;
    case 0xbbc:
      FUN_130035d50((longlong *)param_3[1],param_1,*param_3);
      return 1;
    case 0xbbd:
      uVar23 = FUN_130014f70(param_3[1],(int *)*param_3);
      return (uVar23 & 0xff) * 2 - 1;
    case 0xbbe:
      uVar23 = FUN_130014e10(param_3[1],(int *)*param_3,(char)param_3[2]);
      return (uVar23 & 0xff) * 2 - 1;
    case 0xbbf:
      bVar9 = FUN_130014a50(*param_3);
      return (ulonglong)bVar9 * 2 - 1;
    case 0xbc0:
      uVar13 = FUN_1300111c0(param_1,*param_3);
      return (longlong)(int)uVar13;
    case 0xbc1:
      FUN_130022a00((undefined4 *)*param_3,(undefined4 *)(param_1 + 0xc0));
      return 1;
    case 0xbc2:
      puVar7 = (undefined2 *)*param_3;
      puVar22 = (undefined8 *)param_3[1];
      uVar24 = FUN_130010540(param_1,&local_1e0,param_3[2]);
      if ((char)uVar24 != '\0') {
        if (puVar7 != (undefined2 *)0x0) {
          *puVar7 = local_1d8;
        }
        if (puVar22 == (undefined8 *)0x0) {
          return 1;
        }
        *puVar22 = CONCAT71(local_1e0._1_7_,(char)local_1e0);
        return 1;
      }
      goto LAB_130025e4f;
    case 0xbc3:
      FUN_130035dd0((longlong *)param_3[2],(longlong *)*param_3,param_3[1]);
      return 1;
    case 0xbc4:
      uVar24 = FUN_130035100((longlong *)*param_3,(ulonglong *)param_3[1],param_3[2]);
      cVar8 = (char)uVar24;
joined_r0x000130025d29:
      if (cVar8 != '\0') {
        return 1;
      }
      break;
    case 0xbc5:
      if ((int)param_3[2] == 0) {
        uVar23 = FUN_13001c380(param_1,(uint *)*param_3,param_3[1]);
        return (uVar23 & 0xff) * 2 - 1;
      }
      goto LAB_130025e4f;
    }
    goto switchD_1300248e8_caseD_3;
  }
  if (param_2 == 1000) {
    puVar4 = (ulonglong *)*param_3;
    uVar23 = FUN_130009ac0(param_1,param_3[1],(ulonglong)(uint)param_3[2],(undefined *)param_3[3],
                           param_3[4]);
    *puVar4 = uVar23;
    return 1;
  }
  if (100 < param_2) goto switchD_1300248e8_caseD_3;
  pIVar33 = &IMAGE_DOS_HEADER_130000000;
  uVar28 = 0xffffffffffffffff;
  switch(param_2) {
  case 0:
    uVar34 = 1;
    uVar24 = 0;
    pcVar17 = " $arm";
    netnode_check(param_1 + 0xb0);
    FUN_130005e00(param_1,pcVar17,uVar24,uVar34);
    puVar22 = FUN_130052490(param_1);
    *(undefined8 **)(param_1 + 0x238) = puVar22;
    FUN_130032dc0(param_1);
    *(undefined4 *)(param_1 + 0x210) = 8;
    FUN_130026c50("Edit/Other/Create","arm:ForceBLJump","Force BL ~j~ump",0,0,param_1 + 0x1d8,
                  param_1,8);
    FUN_130026c50("Edit/Other/Create","arm:ForceBLCall","~F~orce BL call",0,0,param_1 + 0x1f0,
                  param_1,8);
    add_idc_func(&PTR_s_force_bl_jump_13005eea0);
    add_idc_func(&PTR_s_force_bl_call_13005eec8);
    hook_event_listener(3,param_1 + 0x78,&LPH,0);
    hook_event_listener(1,param_1 + 0x90,&LPH,0);
    ppuVar29 = &PTR_DAT_13005f6a0;
    plVar2 = (longlong *)(param_1 + 0x1c0);
    do {
      iVar14 = register_custom_data_format(*ppuVar29);
      if (iVar14 != -1) {
        attach_custom_data_format(0,iVar14);
      }
      uVar23 = *(longlong *)(param_1 + 0x1c8) + 1;
      if (*(ulonglong *)(param_1 + 0x1d0) < uVar23) {
        lVar25 = qvector_reserve(plVar2,*plVar2,uVar23,4);
        *plVar2 = lVar25;
      }
      *(int *)(*plVar2 + *(longlong *)(param_1 + 0x1c8) * 4) = iVar14;
      *(longlong *)(param_1 + 0x1c8) = *(longlong *)(param_1 + 0x1c8) + 1;
      ppuVar29 = ppuVar29 + 1;
    } while (ppuVar29 !=
             (undefined **)
             "STARTITEM 1\n@0:1350[]\nARM architecture options\n%/%*\n <##Base architecture##ARMv4:R>     <##VFP instructions##None:r>\n <ARMv4T:R>                         <VFPv1:r>\n <ARMv5T:R>                         <VFPv2:r>\n <ARMv5TEJ:R>                       <VFPv3:r>\n <XScale:R>                         <VFPv4:r>\n <ARMv6:R>                          <VFPv8:r>2>\n <ARMv6T2:R>   <##Other options#Image is BE-8 format \\: big-endian data but little-endian code#BE-8 code (ARMB):C>7>\n <ARMv6-M:R>   <##Thumb instructions##No:r>\n <ARMv7-M:R>   <Thumb:r>                   \n <ARMv7-A&R:R> <Thumb-2:r>3>\n <ARMv8-A:R>     <##ARM instructions##No:r>\n <ARMv8-M:R>   <Yes:r>4>\n <ARMv9:R>\n <Any:R>1>\n <##Advanced SIMD (NEON)##No:R>   <##Wireless MMX##None:r>\n <Yes:R>                          <WMMXv1:r>\n <Yes with FMA:R>                 <WMMXv2:r>6>\n <v8:R>5>\n <##M-Profile Vector Extension (Helium)##No:R>\n <MVE-I (integer):R>\n <MVE-F (integer and floating point):R>8>\n <##Coprocessors with enabled Custom Datapath##0:C><1:C><2:C><3:C><4:C><5:C><6:C><7:C>9>\n"
            );
    _guard_check_icall();
    goto switchD_1300248e8_caseD_3;
  case 1:
    piVar30 = *(int **)(param_1 + 0x1c0);
    piVar5 = piVar30 + *(longlong *)(param_1 + 0x1c8);
    for (; piVar30 != piVar5; piVar30 = piVar30 + 1) {
      if (*piVar30 != -1) {
        unregister_custom_data_format();
      }
    }
    if (*(longlong *)(param_1 + 0x1c0) != 0) {
      *(undefined8 *)(param_1 + 0x1c8) = 0;
      qfree();
      *(undefined8 *)(param_1 + 0x1c0) = 0;
      *(undefined8 *)(param_1 + 0x1d0) = 0;
    }
    (**(code **)callui_exref)(0x80,"arm:ForceBLJump");
    (**(code **)callui_exref)(0x80,"arm:ForceBLCall");
    FUN_130033810(param_1);
    FUN_1300067c0(param_1);
    del_idc_func("force_bl_call");
    del_idc_func("force_bl_jump");
    unhook_event_listener(3,param_1 + 0x78);
    *(undefined8 *)(param_1 + 0xb0) = 0xffffffffffffffff;
    clr_module_data(DAT_130078fe0);
    FUN_1300544c0(*(undefined8 **)(param_1 + 0x238));
    *(undefined8 *)(param_1 + 0x238) = 0;
    goto switchD_1300248e8_caseD_3;
  case 2:
    iVar14 = (int)*param_3;
    uVar23 = param_3[1];
    if ((char)uVar23 == '\0') {
      pIVar33 = (IMAGE_DOS_HEADER *)CONCAT71(0x1300000,(iVar14 - 2U & 0xfffffffd) == 0);
      setinf_flag(3,0x20);
    }
    FUN_1300242d0(param_1);
    if ((iVar14 < 3) && (iVar14 != 0)) {
      if (*(char *)(param_1 + 0x214) != '\0') {
switchD_130025b10_caseD_7e3:
        uVar23 = param_1;
        uVar24 = FUN_130030570((undefined4 *)(param_1 + 0xc0),param_1);
        if ((char)uVar24 == '\0') {
          FUN_130026f70(param_1,uVar23,pIVar33,param_4);
        }
      }
    }
    else {
      pcVar17 = "ARMv4T";
      if (iVar14 != 0) {
        pcVar17 = "XScale";
      }
      uVar24 = FUN_130030fb0((int *)(param_1 + 0xc0),pcVar17,pIVar33,param_4);
      if ((char)uVar24 != '\0') {
        FUN_130030870((undefined4 *)(param_1 + 0xc0),param_1);
      }
      if ((char)uVar23 == '\0') {
        cVar8 = getinf_flag(3,0x20);
        pcVar17 = "ARM";
        if (cVar8 != '\0') {
          pcVar17 = "ARMB";
        }
        sVar19 = strlen(pcVar17);
        sVar16 = 0x10;
        if (sVar19 < 0x10) {
          sVar16 = sVar19;
        }
        setinf_buf(1,pcVar17,sVar16);
      }
    }
  default:
    goto switchD_1300248e8_caseD_3;
  case 4:
    pIVar33 = (IMAGE_DOS_HEADER *)0x0;
    lVar25 = *(longlong *)(param_1 + 0x10);
    FUN_130023d30(*param_3,lVar25,0,param_4);
    iVar14 = getinf(5);
    if (iVar14 == 2) {
      FUN_1300242d0(param_1);
    }
    uVar23 = getinf(10);
    if ((((uVar23 & 2) != 0) && (*(longlong *)(*(longlong *)(param_1 + 0x10) + 0x58) != 0)) &&
       (cVar8 = is_debugger_on(), cVar8 == '\0')) {
      pbVar35 = *(byte **)(*(longlong *)(param_1 + 0x10) + 0x58);
      bVar10 = *pbVar35;
      while (bVar10 != 0) {
        uVar24 = getinf(0x13);
        bVar10 = *pbVar35;
        pIVar33 = *(IMAGE_DOS_HEADER **)(pbVar35 + 8);
        lVar25 = getinf(0x14);
        param_4 = (uint *)0x0;
        uVar28 = FUN_13000a200(uVar24,lVar25,pIVar33,(void *)0x0,(ulonglong)bVar10,3);
        uVar23 = getinf(0x14);
        if (uVar28 < uVar23) {
          do {
            split_sreg_range(uVar28,0x14,0);
            bVar10 = *pbVar35;
            pIVar33 = *(IMAGE_DOS_HEADER **)(pbVar35 + 8);
            lVar25 = getinf(0x14);
            param_4 = (uint *)0x0;
            uVar28 = FUN_13000a200(uVar28 + 1,lVar25,pIVar33,(void *)0x0,(ulonglong)bVar10,3);
            uVar23 = getinf(0x14);
          } while (uVar28 < uVar23);
        }
        pbVar35 = pbVar35 + 0x10;
        bVar10 = *pbVar35;
      }
      FUN_130015c10();
    }
    uVar24 = FUN_1300135c0();
    if ((char)uVar24 == '\0') {
      FUN_130024350(&DAT_13005ef10,lVar25,pIVar33,param_4);
    }
    *(undefined1 *)(param_1 + 0x214) = 1;
    uVar24 = 0x41;
    netnode_supdel_all(*(undefined8 *)(param_1 + 0xb0));
    FUN_130026f30(param_1);
    FUN_130026ec0(param_1,uVar24,pIVar33,param_4);
    goto switchD_1300248e8_caseD_3;
  case 5:
    goto switchD_1300248e8_caseD_5;
  case 8:
    plVar2 = (longlong *)param_3[3];
    lVar25 = FUN_130027520(param_1,(char *)*param_3,(uint)param_3[1],(ulonglong *)param_3[2],
                           (char)param_3[4]);
    if (lVar25 == 0) {
      return 1;
    }
    if (plVar2 != (longlong *)0x0) {
      *plVar2 = lVar25;
      return 0xffffffffffffffff;
    }
    goto LAB_130025e4f;
  case 9:
    pcVar17 = (char *)*param_3;
    cVar8 = FUN_130031580((int *)(param_1 + 0xc0),pcVar17,0x130000000,param_4);
    if (cVar8 == '\0') goto LAB_130025e4f;
    FUN_130030870((undefined4 *)(param_1 + 0xc0),param_1);
    if ((*(int *)(param_1 + 0xc0) < 0xe) ||
       ((*(int *)(param_1 + 0xc4) != 0 && (*(int *)(param_1 + 0xc4) == 0x4d)))) {
      setinf_flag(3,4,0);
      puVar1 = (uint *)(*(longlong *)(param_1 + 0x10) + 8);
      *puVar1 = *puVar1 & 0xefffdfff;
    }
    iVar14 = strcmp(pcVar17,"ARMv7");
    if ((iVar14 == 0) && ((iVar14 = getinf(5), iVar14 == 0xb || (iVar14 = getinf(5), iVar14 == 10)))
       ) {
      setinf_flag(0x43,4,1);
    }
    goto switchD_1300248e8_caseD_3;
  case 10:
    iVar14 = FUN_130002ab0(param_1,(longlong *)*param_3);
    uVar23 = (ulonglong)iVar14;
    break;
  case 0xb:
    uVar11 = FUN_13000d9a0(param_1,(undefined8 *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    uVar23 = uVar28;
    if ((int)CONCAT62(extraout_var_00,uVar11) != 0) {
      uVar23 = 1;
    }
    break;
  case 0xc:
    FUN_13001d420(param_1,(longlong *)*param_3);
    uVar23 = 1;
    break;
  case 0xd:
    FUN_13001c4d0(param_1,(longlong *)*param_3);
    uVar23 = 1;
    break;
  case 0xe:
    FUN_130020ce0(param_1,(longlong *)*param_3,(longlong *)param_3[1]);
    uVar23 = 1;
    break;
  case 0xf:
    FUN_130020bf0(param_1,(longlong *)*param_3,param_3[1]);
    uVar23 = 1;
    break;
  case 0x10:
    FUN_13001be50(param_1,(longlong *)*param_3);
    uVar23 = 1;
    break;
  case 0x11:
    thunk_FUN_13001da40((longlong *)*param_3,
                        IMAGE_DOS_HEADER_130000000.e_magic +
                        (&switchD_1300248e8::switchdataD_130025e70)
                        [(&switchD_1300248e8::switchdataD_130025f70)[param_2]],
                        &IMAGE_DOS_HEADER_130000000,param_4);
    uVar23 = 1;
    break;
  case 0x12:
    thunk_FUN_13001e950((longlong *)*param_3);
    uVar23 = 1;
    break;
  case 0x13:
    uVar23 = thunk_FUN_13001de70((longlong *)*param_3,(byte *)param_3[1],&IMAGE_DOS_HEADER_130000000
                                 ,param_4);
    uVar23 = (uVar23 & 0xff) * 2 - 1;
    break;
  case 0x16:
    FUN_1300202b0(param_1,(longlong *)*param_3,(char)param_3[1]);
    uVar23 = 1;
    break;
  case 0x19:
    plVar2 = (longlong *)*param_3;
    lVar25 = *plVar2;
    lVar15 = get_sreg(lVar25,0x14);
    cVar8 = is_loaded(lVar25);
    if ((*(char *)((longlong)plVar2 + 0x2b) == '\x02') || (*(int *)(param_1 + 0xd8) == 0)) {
LAB_130024bde:
      lVar26 = 0;
    }
    else {
      lVar26 = 0;
      if (cVar8 != '\0') {
        lVar26 = lVar15;
      }
      if (*(int *)(param_1 + 0xd4) == 0) {
        lVar26 = 1;
      }
      else if ((lVar26 == -1) &&
              ((lVar25 == 0 || (lVar26 = get_sreg(lVar25 + -1,0x14), lVar26 == -1))))
      goto LAB_130024bde;
    }
    plVar2[(longlong)(0x14 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) + 7] = lVar26;
    goto switchD_1300248e8_caseD_3;
  case 0x1b:
    uVar23 = *param_3;
    uVar28 = get_flags_ex(uVar23,4);
    if ((uVar28 & 0x600) == 0) {
      uVar24 = FUN_130009480(param_1,uVar23);
      iVar14 = (int)uVar24;
      if (((iVar14 != 0) && ((uVar28 >> 0xc & 1) == 0)) &&
         (cVar8 = create_align(uVar23,(longlong)iVar14,0), cVar8 == '\0')) {
        if (iVar14 == 4) {
          iVar14 = get_dword();
          bVar9 = iVar14 == 0;
        }
        else {
          sVar12 = get_word(uVar23);
          bVar9 = sVar12 == 0;
        }
        if (!bVar9) {
          iVar14 = create_insn(uVar23,0);
          return (longlong)iVar14;
        }
      }
      cVar8 = is_loaded(uVar23);
      uVar21 = uVar23;
      while (((cVar8 != '\0' && (uVar28 == 0)) &&
             (cVar8 = FUN_13001a300(param_1,uVar21), cVar8 != '\0'))) {
        uVar21 = get_item_end(uVar21);
        uVar28 = get_flags_ex(uVar21,4);
        cVar8 = is_loaded(uVar21);
      }
      uVar23 = uVar21 - uVar23;
    }
    else {
      lVar25 = get_item_end(uVar23);
      uVar23 = lVar25 - uVar23;
    }
    break;
  case 0x1c:
    FUN_130005380(param_1,*param_3);
    uVar23 = 1;
    break;
  case 0x1d:
    uVar23 = *param_3;
    uVar28 = param_3[2];
    uVar21 = param_3[3];
    if (((param_3[1] == 0) && (uVar13 = get_flags_ex(uVar23,4), (uVar13 & 0x600) == 0x600)) &&
       (uVar23 = get_item_end(uVar23), uVar23 <= uVar21 + uVar28)) goto LAB_130025e4f;
    goto switchD_1300248e8_caseD_3;
  case 0x1e:
    uVar23 = *param_3;
    pcVar17 = (char *)param_3[1];
    cVar8 = segtype(uVar23);
    if ((cVar8 != '\n') && (iVar14 = strcmp(pcVar17,"_GLOBAL_OFFSET_TABLE_"), iVar14 == 0)) {
      FUN_130023cb0(param_1,uVar23);
    }
    goto switchD_1300248e8_caseD_3;
  case 0x20:
    plVar2 = (longlong *)*param_3;
    uVar13 = ((int)param_3[1] != 0) + 4;
    if (*(int *)(param_1 + 0xd4) == 0) {
      bVar9 = true;
    }
    else {
      lVar25 = get_sreg(plVar2[2],0x14);
      bVar9 = lVar25 - 1U < 0xfffffffffffffffe;
    }
    uVar32 = uVar13 | 2;
    if (!bVar9) {
      uVar32 = uVar13;
    }
    uVar23 = FUN_130013730(param_1,plVar2,uVar32);
    uVar23 = (uVar23 & 0xff) * 2 - 1;
    break;
  case 0x21:
    if (((((*(byte *)(*param_3 + 0x20) & 0xf) != 0xe) ||
         (sVar12 = *(short *)(*param_3 + 0x18), sVar12 == 0x11a)) || (sVar12 == 0x11b)) ||
       (uVar23 = uVar28, (ushort)(sVar12 - 0x1d4U) < 2)) {
switchD_1300257f1_caseD_2:
      uVar23 = 1;
    }
switchD_1300257f1_caseD_0:
    break;
  case 0x22:
    uVar23 = FUN_130013600(param_1,(longlong *)*param_3);
    uVar23 = (uVar23 & 0xff) * 2 - 1;
    break;
  case 0x23:
    uVar23 = FUN_130015090(param_1,*param_3,'\0');
    uVar23 = (uVar23 & 0xff) * 2 - 1;
    break;
  case 0x24:
    uVar23 = FUN_130015e90(param_1,(longlong *)*param_3,1);
    uVar23 = (ulonglong)(int)uVar23;
    break;
  case 0x25:
    uVar23 = FUN_130015090(param_1,*param_3,'\0');
    cVar8 = (char)uVar23;
    goto joined_r0x000130025d29;
  case 0x26:
    uVar23 = *param_3;
    if (((*(short *)(uVar23 + 0x18) == 0xe) || (*(short *)(uVar23 + 0x18) == 0xc)) &&
       ((*(char *)(uVar23 + 0x29) == '\x01' && (*(short *)(uVar23 + 0x2e) == 0xf)))) {
      return 2;
    }
    goto switchD_1300248e8_caseD_3;
  case 0x29:
    uVar24 = FUN_1300412e0((longlong *)*param_3,(longlong *)param_3[1],param_3[2],(uint *)param_3[3]
                          );
    uVar23 = (ulonglong)(int)uVar24;
    break;
  case 0x2a:
    uVar24 = FUN_130041570(*param_3,(uint *)param_3[1]);
    uVar23 = (ulonglong)(int)uVar24;
    break;
  case 0x2b:
    uVar24 = FUN_130009480(param_1,*param_3);
    uVar23 = (ulonglong)(int)uVar24;
    break;
  case 0x2e:
    puVar3 = (undefined4 *)*param_3;
    bVar9 = FUN_130019220(param_1,param_3[1],(char *)param_3[2]);
    *puVar3 = (int)CONCAT71(extraout_var,bVar9);
    uVar23 = 1;
    break;
  case 0x2f:
    uVar23 = uVar28;
    switch(*(undefined1 *)(*param_3 + 1)) {
    case 0:
    case 1:
    case 3:
    case 8:
    case 9:
    case 10:
    case 0xb:
    case 0xc:
    case 0xd:
      goto switchD_1300257f1_caseD_0;
    default:
      goto switchD_1300257f1_caseD_2;
    }
  case 0x30:
    uVar23 = FUN_13000ff30(*param_3,param_3[1]);
    uVar23 = (uVar23 & 0xff) * 2 - 1;
    break;
  case 0x33:
    lVar25 = FUN_1300093a0((longlong *)*param_3,(uint)param_3[1],param_3[2],(uint)param_3[3]);
    uVar23 = (ulonglong)(int)lVar25;
    break;
  case 0x34:
    pbVar35 = (byte *)*param_3;
    uVar24 = FUN_1300135c0();
    iVar14 = FUN_130008da0(pbVar35,'\0',(int *)0x0,(char)uVar24);
    uVar23 = (ulonglong)(iVar14 + 1);
    break;
  case 0x37:
    uVar24 = FUN_130014ab0(param_1,(ulonglong *)*param_3,(ulonglong *)param_3[1],
                           (ulonglong *)param_3[2]);
    uVar23 = (ulonglong)(int)uVar24;
    break;
  case 0x39:
    if (((undefined8 *)*param_3 == (undefined8 *)0x0) ||
       (uVar24 = FUN_13001a3d0(param_1,(undefined8 *)*param_3), (char)uVar24 == '\0')) {
      uVar23 = 0xffffffffffffffff;
    }
    break;
  case 0x3b:
    FUN_13000c530(param_1,(undefined8 *)*param_3,'\0');
    uVar23 = 1;
    break;
  case 0x3c:
    puVar3 = (undefined4 *)*param_3;
    uVar24 = FUN_130008770();
    *puVar3 = (int)uVar24;
    uVar23 = 1;
    break;
  case 0x3f:
    invalidate_regfinder_cache(param_3[1],*param_3,(int)param_3[2]);
    goto switchD_1300248e8_caseD_3;
  case 0x40:
    invalidate_regfinder_xrefs_cache(param_3[1],(int)param_3[2]);
    goto switchD_1300248e8_caseD_3;
  case 0x41:
    invalidate_regfinder_cache(param_3[1],*param_3,0);
    goto switchD_1300248e8_caseD_3;
  case 0x42:
    invalidate_regfinder_xrefs_cache(param_3[1],1);
    goto switchD_1300248e8_caseD_3;
  case 0x43:
    uVar23 = *param_3;
    uVar28 = param_3[1];
    uVar21 = param_3[2];
    puVar4 = (ulonglong *)param_3[3];
    cVar8 = segtype(*puVar4);
    if (cVar8 == '\x02') {
      if ((((uVar23 != 0xffffffffffffffff) &&
           (uVar13 = get_flags_ex(uVar23,4), (uVar13 & 0x600) == 0x600)) &&
          ((uVar13 & 0xf000000) == 0x5000000)) &&
         ((cVar8 = get_refinfo(&local_1d0,uVar23,1), cVar8 != '\0' && (uStack_1c8 == uVar28))))
      goto LAB_130025e4f;
      *puVar4 = *puVar4 & 0xfffffffffffffffe;
      if (((char)uVar21 != '\0') &&
         ((uVar20 = get_flags_ex(uVar28 & 0xfffffffffffffffe,4), (uVar20 & 0x600) == 0 &&
          (uVar24 = FUN_130019e70(param_1,uVar23,uVar28,uVar23 != 0xffffffffffffffff),
          (char)uVar24 != '\0')))) {
        return 1;
      }
    }
    if ((((uVar23 == 0xffffffffffffffff) && ((char)uVar21 != '\0')) &&
        (cVar8 = is_loaded(uVar28), cVar8 != '\0')) &&
       (uVar23 = get_flags_ex(uVar28,4), (uVar23 & 0x600) == 0)) {
      cVar8 = FUN_13001a300(param_1,uVar28);
      goto joined_r0x000130025d29;
    }
    goto switchD_1300248e8_caseD_3;
  case 0x48:
    uVar23 = param_3[1];
    plVar2 = (longlong *)param_3[2];
    if (7 < *(byte *)(*param_3 + 6)) {
      *plVar2 = *plVar2 + ((longlong)*(int *)(uVar23 + 0x18) & 0xfffffffffffffffeU);
      uVar13 = *(uint *)(uVar23 + 0x18);
      uVar23 = get_sreg(*plVar2,0x14);
      if (uVar23 == (uVar13 & 1)) {
        return 1;
      }
      lVar25 = *plVar2;
      FUN_130001c80(local_1a8);
      iVar14 = decode_insn(local_1a8,lVar25);
      if (0 < iVar14) {
        do {
          lVar25 = get_item_end(lVar25);
          cVar8 = is_basic_block_end(local_1a8,0);
          if (cVar8 != '\0') break;
          iVar14 = decode_insn(local_1a8);
        } while (0 < iVar14);
        if (lVar25 != -1) {
          param_4 = (uint *)0x0;
          del_items(*plVar2,1,lVar25 - *plVar2);
        }
      }
      FUN_130016b30(0x57,*plVar2,(ulonglong)(uVar13 & 1),param_4);
      return 1;
    }
    goto switchD_1300248e8_caseD_3;
  case 0x50:
    puVar22 = (undefined8 *)get_func(*param_3);
    if (puVar22 == (undefined8 *)0x0) {
      return 1;
    }
    FUN_13000c530(param_1,puVar22,'\x01');
    return 1;
  case 0x51:
    uVar23 = FUN_1300082e0(param_1,(longlong *)*param_3,(longlong *)param_3[1]);
    uVar23 = uVar23 & 0xff;
    break;
  case 0x52:
    bVar9 = FUN_13001a5b0((longlong *)*param_3,(ulonglong *)param_3[1],param_3[2]);
    uVar23 = (ulonglong)bVar9;
    break;
  case 0x54:
    if ((uint)param_3[2] < 5) {
      uVar23 = FUN_130053ac0(param_1,(longlong *)*param_3,param_3[1],
                             param_3[1] + ((longlong)(int)(uint)param_3[2] + 1) * 0x28,0);
      return (uVar23 & 0xff) * 2 - 1;
    }
    goto LAB_130025e4f;
  case 0x56:
    uVar34 = 0;
    uVar24 = 0xffffffffffffffff;
    invalidate_regfinder_cache(0xffffffffffffffff);
    FUN_130024390((longlong *)(param_1 + 0x228));
    FUN_130005e00(param_1,uVar24,uVar34,param_4);
    uVar23 = FUN_130024400(param_1);
    setinf_flag(3,0x20,uVar23 & 0xff);
switchD_1300248e8_caseD_5:
    uVar11 = netnode_altval(*(undefined8 *)(param_1 + 0xb0),0xffffffffffffffff,0x41);
    *(undefined2 *)(param_1 + 0xb8) = uVar11;
    *(undefined1 *)(param_1 + 0x214) = 1;
    lVar25 = getinf_buf(1,&local_1e0,0x10);
    if (lVar25 == 0) {
      local_1e0._0_1_ = '\0';
    }
    local_1d0 = (char *)0x0;
    uStack_1c8 = 0;
    local_1c0 = 0;
    sVar16 = strlen((char *)&local_1e0);
    lVar25 = sVar16 + 1;
    pcVar17 = (char *)0x0;
    if (lVar25 != 0) {
      param_4 = (uint *)0x1;
      pcVar17 = (char *)qvector_reserve(&local_1d0,0,lVar25);
      local_1d0 = pcVar17;
    }
    uStack_1c8 = lVar25;
    memmove(pcVar17,&local_1e0,sVar16);
    local_1d0[sVar16] = '\0';
    pcVar17 = "";
    if (uStack_1c8 != 0) {
      pcVar17 = local_1d0;
    }
    pIVar33 = (IMAGE_DOS_HEADER *)0x3;
    iVar14 = _strnicmp(pcVar17,"ARM",3);
    if (local_1d0 != (char *)0x0) {
      uStack_1c8 = 0;
      qfree();
    }
    if (iVar14 == 0) {
      pcVar17 = (char *)0x20;
      cVar8 = getinf_flag(3);
      uVar23 = FUN_130024400(param_1);
      if (cVar8 != (char)uVar23) {
        FUN_1300064c0("** Fixed processor name according to endianness defined in idainfo\n",pcVar17
                      ,pIVar33,param_4);
        goto LAB_130024ea5;
      }
    }
    else {
LAB_130024ea5:
      cVar8 = getinf_flag(3,0x20);
      pcVar17 = "ARM";
      if (cVar8 != '\0') {
        pcVar17 = "ARMB";
      }
      pIVar18 = (IMAGE_DOS_HEADER *)strlen(pcVar17);
      pIVar33 = (IMAGE_DOS_HEADER *)0x10;
      if (pIVar18 < (IMAGE_DOS_HEADER *)0x10) {
        pIVar33 = pIVar18;
      }
      setinf_buf(1);
    }
    FUN_130026ec0(param_1,pcVar17,pIVar33,param_4);
    FUN_1300235f0(param_1,'\0',pIVar33,param_4);
    goto switchD_1300248e8_caseD_3;
  case 0x57:
    uVar23 = *param_3 & 0xfffffffffffffffe;
    uVar31 = (undefined1)param_3[1];
    uVar24 = FUN_1300302c0(uVar23);
    if ((char)uVar24 == '\0') goto LAB_1300252e0;
    goto switchD_1300248e8_caseD_3;
  case 0x58:
switchD_1300248e8_caseD_58:
    lVar25 = get_sreg(*param_3 & 0xfffffffffffffffe,0x14);
    uVar23 = (ulonglong)(lVar25 == 1);
    break;
  case 0x5b:
    if (*param_3 != 0) {
      FUN_130010e80(param_1,*param_3,param_3[1]);
      return 1;
    }
LAB_130025e4f:
    uVar23 = 0xffffffffffffffff;
    break;
  case 0x5c:
    iVar14 = FUN_130014640(param_1,(longlong *)param_3[1],(undefined4 *)*param_3);
    if (iVar14 == 0) {
      iVar14 = -1;
    }
    uVar23 = (ulonglong)iVar14;
    break;
  case 0x5d:
    if ((*param_3 == 0x45485f5041525345) && (param_3[1] != 0)) {
      *(ulonglong *)(param_1 + 0xa8) = param_3[1];
    }
    goto switchD_1300248e8_caseD_3;
  case 0x5e:
    FUN_130039010(*param_3);
    goto switchD_1300248e8_caseD_3;
  case 0x5f:
    netnode_check(param_1 + 0xb0," $arm",0,1);
    goto switchD_1300248e8_caseD_3;
  case 0x60:
    uVar24 = FUN_1300011e0(param_1,(longlong *)param_3[5],*param_3,(char)param_3[1],param_3[2],
                           (uint *)param_3[3],(longlong)(int)param_3[4]);
    uVar23 = (ulonglong)(int)uVar24;
    break;
  case 0x62:
    uVar23 = *(ulonglong *)(param_1 + 0x238);
    break;
  case 100:
    uVar23 = param_3[1];
    if (*(short *)(uVar23 + 0x18) == 0xc) {
      uVar27 = 2;
    }
    else if (*(short *)(uVar23 + 0x18) != 0xe) goto switchD_1300248e8_caseD_3;
    *(undefined4 *)*param_3 = uVar27;
    if (*(char *)(uVar23 + 0x79) == '\x05') {
      return 3;
    }
    if (*(char *)(uVar23 + 0x51) == '\x05') {
      return 2;
    }
switchD_1300248e8_caseD_3:
    uVar23 = 0;
  }
  return uVar23;
}

