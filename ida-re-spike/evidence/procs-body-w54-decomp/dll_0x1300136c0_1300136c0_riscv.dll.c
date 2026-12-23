// requested: 0x1300136c0
// resolved: FUN_1300136c0 @ 1300136c0


ulonglong FUN_1300136c0(longlong param_1,longlong param_2,longlong *param_3,undefined8 param_4)

{
  undefined4 *puVar1;
  uint *puVar2;
  char cVar3;
  byte bVar4;
  bool bVar5;
  undefined2 uVar6;
  uint uVar7;
  int iVar8;
  undefined8 *puVar9;
  char *pcVar10;
  undefined6 extraout_var_00;
  undefined7 extraout_var;
  undefined8 uVar11;
  longlong lVar12;
  longlong *plVar13;
  undefined **ppuVar14;
  ulonglong uVar15;
  undefined4 uVar16;
  IMAGE_DOS_HEADER *pIVar17;
  longlong local_res10;
  char *local_28;
  longlong local_20;
  undefined8 local_18;
  
  if (0x7d4 < param_2) {
    if (0x7e4 < param_2) {
      switch(param_2) {
      case 3000:
        puVar9 = (undefined8 *)*param_3;
        lVar12 = param_3[1];
        if (lVar12 == -1) {
          plVar13 = (longlong *)get_first_seg();
          if (plVar13 == (longlong *)0x0) {
            *puVar9 = 0xffffffffffffffff;
            return 1;
          }
          lVar12 = *plVar13;
        }
        uVar11 = get_sreg(lVar12,100);
        *puVar9 = uVar11;
        return 1;
      case 0xbb9:
        if (param_3[1] == -1) {
          set_default_sreg_value(0);
          return 1;
        }
        split_sreg_range(param_3[1],100,*param_3,3,1);
        return 1;
      case 0xbba:
        lVar12 = *param_3;
        bVar5 = FUN_1300089e0(param_1,param_3[1]);
        *(bool *)lVar12 = bVar5;
        return 1;
      case 0xbbb:
        cVar3 = FUN_130016d00((longlong *)*param_3,param_1,param_3[1]);
        break;
      case 0xbbc:
        FUN_130016db0((longlong *)param_3[1],param_1,*param_3);
        return 1;
      case 0xbbd:
        FUN_130016e30((longlong *)param_3[2],(longlong *)*param_3,param_3[1]);
        return 1;
      case 0xbbe:
        uVar11 = FUN_130016760((longlong *)*param_3,(ulonglong *)param_3[1],param_3[2]);
        return (ulonglong)((char)uVar11 != '\0');
      default:
        return 0;
      }
      goto joined_r0x000130014192;
    }
    if (param_2 == 0x7e4) {
      if (((int)param_3[1] == 0xb0) || ((int)param_3[1] == 0x100)) {
        *(ulonglong *)(*param_3 + 8) =
             (ulonglong)(byte)(&DAT_130021f18)[(ulonglong)*(uint *)(param_1 + 0x78) * 0x10];
        return 1;
      }
      return 0;
    }
    switch(param_2) {
    case 0x7d8:
      uVar15 = FUN_13000c8a0(param_1,(undefined4 *)*param_3,(undefined8 *)param_3[1],
                             (ulonglong)*(byte *)(param_3 + 2));
      bVar4 = (byte)uVar15;
      goto LAB_130013fab;
    case 0x7d9:
      uVar15 = 0;
      break;
    case 0x7da:
      uVar15 = (ulonglong)*(uint *)(param_3 + 3);
      break;
    default:
      return 0;
    case 0x7dc:
      FUN_1300102d0(param_1,(longlong *)*param_3,(longlong *)param_3[1]);
      return 1;
    case 0x7df:
      puVar2 = (uint *)*param_3;
      uVar7 = FUN_1300112b0(param_1,param_3[1],(longlong *)param_3[2]);
      *puVar2 = uVar7;
      return 1;
    case 0x7e0:
      FUN_130011280(param_1);
      return 1;
    }
    uVar11 = FUN_13000c660(param_1,(longlong *)*param_3,uVar15,param_4);
    bVar4 = (byte)uVar11;
LAB_130013fab:
    return (ulonglong)bVar4 * 2 - 1;
  }
  if (param_2 == 0x7d4) {
    uVar15 = FUN_13000d9a0(param_1,(uint *)*param_3,*(uint *)(param_3 + 1));
    cVar3 = (char)uVar15;
joined_r0x000130014192:
    if (cVar3 == '\0') {
      return 0;
    }
    return 1;
  }
  pIVar17 = &IMAGE_DOS_HEADER_130000000;
  uVar15 = 0xffffffffffffffff;
  switch(param_2) {
  case 0:
    hook_event_listener(3,param_1 + 0x80,&LPH,0);
    netnode_check(param_1 + 0x98,"$ riscv",0,1);
    read_ioports(param_1 + 0x1d8,0,"riscv.cfg",0);
    uVar6 = register_custom_fixup(param_1 + 0xa0);
    *(undefined2 *)(param_1 + 0x1b8) = uVar6;
    uVar6 = register_custom_fixup(param_1 + 0xd8);
    *(undefined2 *)(param_1 + 0x1ba) = uVar6;
    uVar6 = register_custom_fixup(param_1 + 0x110);
    *(undefined2 *)(param_1 + 0x1bc) = uVar6;
    uVar6 = register_custom_fixup(param_1 + 0x148);
    *(undefined2 *)(param_1 + 0x1be) = uVar6;
    uVar6 = register_custom_fixup(param_1 + 0x180);
    *(undefined2 *)(param_1 + 0x1c0) = uVar6;
    uVar7 = register_custom_refinfo(&DAT_130022888);
    *(uint *)(param_1 + 0x1c4) = uVar7 | 0x40;
    uVar7 = register_custom_refinfo(&DAT_1300228f0);
    *(uint *)(param_1 + 0x1c8) = uVar7 | 0x40;
    uVar7 = register_custom_refinfo(&DAT_130022958);
    *(uint *)(param_1 + 0x1cc) = uVar7 | 0x40;
    uVar7 = register_custom_refinfo(&DAT_1300229b0);
    *(uint *)(param_1 + 0x1d0) = uVar7 | 0x40;
    *(undefined4 *)(param_1 + 0xb8) = *(undefined4 *)(param_1 + 0x1c4);
    *(undefined4 *)(param_1 + 0xf0) = *(undefined4 *)(param_1 + 0x1c8);
    *(undefined4 *)(param_1 + 0x128) = *(undefined4 *)(param_1 + 0x1cc);
    *(undefined4 *)(param_1 + 0x160) = *(undefined4 *)(param_1 + 0x1cc);
    *(uint *)(param_1 + 0x198) = uVar7 | 0x40;
    puVar9 = FUN_130018170(param_1);
    *(undefined8 **)(param_1 + 0x1f0) = puVar9;
    break;
  case 1:
    *(undefined4 *)(param_1 + 0x128) = 0x40;
    *(undefined4 *)(param_1 + 0x160) = 0x40;
    *(undefined4 *)(param_1 + 0xb8) = 0x40;
    *(undefined4 *)(param_1 + 0xf0) = 0x40;
    *(undefined4 *)(param_1 + 0x198) = 0x40;
    unregister_custom_refinfo(*(undefined4 *)(param_1 + 0x1cc));
    unregister_custom_refinfo(*(undefined4 *)(param_1 + 0x1c4));
    unregister_custom_refinfo(*(undefined4 *)(param_1 + 0x1c8));
    unregister_custom_refinfo(*(undefined4 *)(param_1 + 0x1d0));
    unregister_custom_fixup(*(undefined2 *)(param_1 + 0x1be));
    unregister_custom_fixup(*(undefined2 *)(param_1 + 0x1bc));
    unregister_custom_fixup(*(undefined2 *)(param_1 + 0x1ba));
    unregister_custom_fixup(*(undefined2 *)(param_1 + 0x1b8));
    unregister_custom_fixup(*(undefined2 *)(param_1 + 0x1c0));
    unhook_event_listener(3,param_1 + 0x80);
    clr_module_data(DAT_130028220);
    FUN_130019530(*(undefined8 **)(param_1 + 0x1f0));
    break;
  case 4:
    uVar11 = 0;
    FUN_130012c90(*param_3,*(longlong *)(param_1 + 0x10),0,param_4);
    FUN_130014620(param_1,'\x01',uVar11,param_4);
    iVar8 = getinf(5);
    if (((iVar8 == 0x12) && (netnode_check(&local_res10,"$ attributes",0,0), local_res10 != -1)) &&
       (lVar12 = netnode_hashval_long(local_res10,"riscv",0x48), lVar12 != 0)) {
      local_28 = (char *)0x0;
      local_20 = 0;
      local_18 = 0;
      lVar12 = netnode_qsupstr(lVar12,&local_28,5,0x53);
      if (0 < lVar12) {
        pcVar10 = "";
        if (local_20 != 0) {
          pcVar10 = local_28;
        }
        pcVar10 = strstr(pcVar10,"xandes");
        if (pcVar10 == (char *)0x0) {
          pcVar10 = "";
          if (local_20 != 0) {
            pcVar10 = local_28;
          }
          pcVar10 = strstr(pcVar10,"xthead");
          if (pcVar10 != (char *)0x0) {
            *(ushort *)(param_1 + 0x1d4) = *(ushort *)(param_1 + 0x1d4) & 0xff7f;
            *(ushort *)(param_1 + 0x1d4) = *(ushort *)(param_1 + 0x1d4) | 0x40;
          }
        }
        else {
          *(ushort *)(param_1 + 0x1d4) = *(ushort *)(param_1 + 0x1d4) & 0xffbf;
          *(ushort *)(param_1 + 0x1d4) = *(ushort *)(param_1 + 0x1d4) | 0x80;
        }
      }
      if (local_28 != (char *)0x0) {
        local_20 = 0;
        qfree();
      }
    }
    FUN_1300130d0(param_1);
    FUN_1300147e0(param_1);
    break;
  case 8:
    plVar13 = (longlong *)param_3[3];
    lVar12 = FUN_130014890(param_1,(char *)*param_3,(int)param_3[1],param_3[2],(char)param_3[4]);
    if (lVar12 == 0) {
      return 1;
    }
    if (plVar13 != (longlong *)0x0) {
      *plVar13 = lVar12;
    }
    return 0xffffffffffffffff;
  case 10:
    uVar6 = thunk_FUN_130007340(param_1,(undefined8 *)*param_3);
    return (longlong)(int)CONCAT62(extraout_var_00,uVar6);
  case 0xb:
    uVar11 = FUN_13000d010(param_1,*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    if ((int)uVar11 != 0) {
      uVar15 = 1;
    }
    return uVar15;
  case 0x11:
    thunk_FUN_1300116f0((longlong *)*param_3);
    return 1;
  case 0x12:
    thunk_FUN_130011e30((longlong *)*param_3);
    return 1;
  case 0x13:
    uVar15 = thunk_FUN_130011a70((longlong *)*param_3,param_3[1],&IMAGE_DOS_HEADER_130000000,param_4
                                );
    return (uVar15 & 0xff) * 2 - 1;
  case 0x20:
    bVar5 = FUN_13000f390(param_1,*param_3);
    if ((int)CONCAT71(extraout_var,bVar5) == 1) {
      uVar15 = 1;
    }
    return uVar15;
  case 0x22:
    lVar12 = *param_3;
    if ((((*(short *)(lVar12 + 0x18) == 3) || (*(short *)(lVar12 + 0x18) == 4)) &&
        (*(char *)(lVar12 + 0x29) == '\x01')) && (*(short *)(lVar12 + 0x2e) == 0)) {
      return 0xffffffffffffffff;
    }
    break;
  case 0x23:
    bVar4 = FUN_13000f350(*param_3);
    return (ulonglong)bVar4 * 2 - 1;
  case 0x24:
    uVar11 = FUN_13000fb20(*param_3);
    return (longlong)(int)uVar11;
  case 0x28:
    bVar4 = FUN_130010290(param_1,*param_3,param_3[1]);
    return (ulonglong)bVar4 * 2 - 1;
  case 0x2b:
    iVar8 = FUN_13000eae0(param_1,*param_3);
    return (longlong)iVar8;
  case 0x2e:
    puVar1 = (undefined4 *)*param_3;
    uVar11 = FUN_13000f3d0(param_1,param_3[1],(char *)param_3[2]);
    *puVar1 = (int)uVar11;
    return 1;
  case 0x37:
    uVar15 = FUN_13000ed50((longlong *)*param_3,(ulonglong *)param_3[1]);
    return uVar15 & 0xff;
  case 0x3b:
    FUN_130016600(param_1,*param_3,'\0');
    return 1;
  case 0x3c:
    *(undefined4 *)*param_3 = 0;
    return 1;
  case 0x3f:
    uVar16 = (undefined4)param_3[2];
    goto LAB_130013ec8;
  case 0x41:
    uVar16 = 0;
LAB_130013ec8:
    invalidate_regfinder_cache(param_3[1],*param_3,uVar16);
    break;
  case 0x50:
    lVar12 = get_func(*param_3);
    if (lVar12 == 0) {
      return 1;
    }
    FUN_130016600(param_1,lVar12,'\x01');
    return 1;
  case 0x51:
    plVar13 = (longlong *)*param_3;
    lVar12 = FUN_13000ca00(param_1,param_3[1]);
    *plVar13 = lVar12;
    return 1;
  case 0x52:
    bVar5 = FUN_1300070c0((ulonglong *)*param_3,(ulonglong *)param_3[1],param_3[2]);
    return (ulonglong)bVar5;
  case 0x56:
    pIVar17 = (IMAGE_DOS_HEADER *)0x0;
    invalidate_regfinder_cache(0xffffffffffffffff);
  case 5:
    FUN_130014620(param_1,'\0',pIVar17,param_4);
    uVar6 = netnode_altval(*(undefined8 *)(param_1 + 0x98),0xffffffffffffffff,0x41);
    *(undefined2 *)(param_1 + 0x1d4) = uVar6;
    iVar8 = netnode_altval(*(undefined8 *)(param_1 + 0x98),0xfffffffffffffffe,0x41);
    if (iVar8 == 0) {
      *(ushort *)(param_1 + 0x1d4) = *(ushort *)(param_1 + 0x1d4) | 0x40;
    }
    cVar3 = getinf_flag(0xb,4);
    if (cVar3 != '\0') {
      *(ushort *)(param_1 + 0x1d4) = *(ushort *)(param_1 + 0x1d4) | 2;
    }
    ppuVar14 = &PTR_DAT_130021f90;
    if ((*(byte *)(param_1 + 0x1d4) & 1) == 0) {
      ppuVar14 = &PTR_DAT_130022460;
    }
    *(undefined ***)(*(longlong *)(param_1 + 0x10) + 0x38) = ppuVar14;
    break;
  case 0x5e:
    FUN_13001a160(*param_3);
    break;
  case 0x5f:
    netnode_check(param_1 + 0x98,"$ riscv",0,1);
    break;
  case 0x60:
    uVar11 = FUN_130001050(param_1,(longlong *)param_3[5],*param_3,(ulonglong)*(byte *)(param_3 + 1)
                           ,param_3[2],param_3[3],(longlong)(int)param_3[4]);
    return (longlong)(int)uVar11;
  case 0x62:
    return *(ulonglong *)(param_1 + 0x1f0);
  case 100:
    lVar12 = param_3[1];
    if (*(short *)(lVar12 + 0x18) == 0x13) {
      if (*(char *)(lVar12 + 0x79) == '\x05') {
        *(undefined4 *)*param_3 = 0;
        return 3;
      }
    }
    else if ((*(short *)(lVar12 + 0x18) == 0x7a) && (*(char *)(lVar12 + 0x51) == '\x05')) {
      *(undefined4 *)*param_3 = 1;
      return 2;
    }
  }
  return 0;
}

