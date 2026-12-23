// requested: 0x13001a480
// resolved: FUN_13001a480 @ 13001a480


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong FUN_13001a480(longlong param_1,longlong param_2,longlong *param_3,undefined8 param_4)

{
  undefined4 *puVar1;
  int *_Str;
  undefined4 uVar2;
  undefined4 uVar3;
  char cVar4;
  byte bVar5;
  bool bVar6;
  undefined2 uVar7;
  uint uVar8;
  int iVar9;
  int iVar10;
  undefined8 *puVar11;
  longlong lVar12;
  size_t sVar13;
  undefined7 extraout_var;
  undefined6 extraout_var_00;
  undefined8 uVar14;
  ulonglong uVar15;
  ushort uVar16;
  ulonglong *puVar17;
  undefined **ppuVar18;
  undefined *puVar19;
  char *pcVar20;
  ulonglong local_res10;
  undefined8 in_stack_ffffffffffffffa8;
  undefined4 uVar21;
  undefined **local_48;
  longlong *local_40;
  undefined8 local_38;
  
  uVar21 = (undefined4)((ulonglong)in_stack_ffffffffffffffa8 >> 0x20);
  if (1000 < param_2) {
    if (param_2 != 0x3e9) {
      if (param_2 == 0x3ef) {
        uVar15 = FUN_130017c70(param_1,*param_3,param_3[1],*(uint *)(param_3 + 2),
                               (undefined *)param_3[4],param_3[5]);
        return uVar15 & 0xff;
      }
      if (param_2 == 0x3f0) {
        uVar15 = FUN_130017e50(param_1,(ulonglong *)*param_3,(uint *)param_3[1],(char *)param_3[2]);
        return (uVar15 & 0xff) * 2 - 1;
      }
      goto switchD_13001a4d7_caseD_2;
    }
    puVar17 = (ulonglong *)*param_3;
    uVar15 = FUN_130017be0(param_3[1]);
LAB_13001ad2e:
    *puVar17 = uVar15;
    goto LAB_13001ad31;
  }
  if (param_2 == 1000) {
    puVar17 = (ulonglong *)*param_3;
    uVar15 = FUN_130017f60(param_1,param_3[1],(undefined *)param_3[3],param_3[4]);
    goto LAB_13001ad2e;
  }
  switch(param_2) {
  case 0:
    netnode_check(param_1 + 0x78,"$ tricore",0,1);
    uVar14 = _UNK_130022558;
    *(undefined8 *)(param_1 + 0x118) = _DAT_130022550;
    *(undefined8 *)(param_1 + 0x120) = uVar14;
    uVar3 = _UNK_13002256c;
    uVar2 = _UNK_130022568;
    uVar21 = _UNK_130022564;
    *(undefined4 *)(param_1 + 0x128) = _DAT_130022560;
    *(undefined4 *)(param_1 + 300) = uVar21;
    *(undefined4 *)(param_1 + 0x130) = uVar2;
    *(undefined4 *)(param_1 + 0x134) = uVar3;
    puVar19 = PTR_FUN_130022578;
    *(undefined **)(param_1 + 0x138) = PTR_FUN_130022570;
    *(undefined **)(param_1 + 0x140) = puVar19;
    *(undefined **)(param_1 + 0x148) = PTR_FUN_130022580;
    uVar7 = register_custom_fixup();
    *(undefined2 *)(param_1 + 0x150) = uVar7;
    uVar8 = register_custom_refinfo(&DAT_130022518);
    *(uint *)(param_1 + 0x154) = uVar8;
    *(uint *)(param_1 + 0x130) = uVar8 | 0x40;
    hook_event_listener(3,param_1 + 0x100,&LPH,0);
    puVar11 = FUN_13001bb70(param_1);
    *(undefined8 **)(param_1 + 0x160) = puVar11;
    uVar15 = 0;
    break;
  case 1:
    *(undefined4 *)(param_1 + 0x130) = 0x40;
    unregister_custom_refinfo(*(undefined4 *)(param_1 + 0x154));
    unregister_custom_fixup(*(undefined2 *)(param_1 + 0x150));
    FUN_130019fe0((longlong *)(param_1 + 0xa0));
    unhook_event_listener(3,param_1 + 0x100);
    clr_module_data(DAT_1300289f0);
    FUN_13001bd90(*(undefined8 **)(param_1 + 0x160));
    uVar15 = 0;
    break;
  default:
    goto switchD_13001a4d7_caseD_2;
  case 4:
    setinf_flag(3,4,0);
    setinf_flag(3,2,1);
    if (*(char *)(param_1 + 0x168) == '\0') {
      local_48 = &PTR_FUN_1300227b8;
      local_40 = (longlong *)(param_1 + 0x80);
      cVar4 = choose_ioport_device2(param_1 + 0x88,"tricore.cfg",&local_48);
      if (cVar4 != '\0') goto LAB_13001a7c4;
    }
    else {
LAB_13001a7c4:
      puVar19 = &DAT_130021ecb;
      if (*(longlong *)(param_1 + 0x90) == 0) {
        pcVar20 = "";
      }
      else {
        pcVar20 = *(char **)(param_1 + 0x88);
        if (pcVar20 == (char *)0x0) goto LAB_13001a843;
      }
      sVar13 = strlen(pcVar20);
      if (sVar13 == 0) {
        *(undefined8 *)(param_1 + 0x90) = 0;
      }
      else {
        FUN_130019d50((longlong *)(param_1 + 0x88),pcVar20,sVar13);
      }
      if (*(longlong *)(param_1 + 0x90) != 0) {
        puVar19 = *(undefined **)(param_1 + 0x88);
      }
      netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar19,0,
                     CONCAT44(uVar21,0x53));
      FUN_130019950((longlong *)(param_1 + 0x80),0x80000007);
    }
LAB_13001a843:
    setinf_flag(3,0x20,0);
    uVar14 = getinf(0x13);
    setinf(0x10,uVar14);
    lVar12 = getinf(0x13);
    auto_mark_range(lVar12,lVar12 + 1,0x14);
    FUN_13001b4e0(param_1);
    uVar15 = 0;
    break;
  case 5:
  case 0x56:
    invalidate_regfinder_cache(0xffffffffffffffff,0xffffffffffffffff,0);
    puVar19 = &DAT_130021ecb;
    if (param_2 == 5) {
      local_48 = (undefined **)0x0;
      local_40 = (longlong *)0x0;
      local_38 = 0;
      lVar12 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),&local_48,0,0x53);
      if (-1 < lVar12) {
        ppuVar18 = (undefined **)&DAT_130021ecb;
        if (local_40 != (longlong *)0x0) {
          ppuVar18 = local_48;
        }
        netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,ppuVar18,0,
                       CONCAT44(uVar21,0x53));
        netnode_supdel(**(undefined8 **)(param_1 + 0xd8),0,0x53);
      }
      if (local_48 != (undefined **)0x0) {
        local_40 = (longlong *)0x0;
        qfree();
      }
    }
    uVar7 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,0x41);
    *(undefined2 *)(param_1 + 0x158) = uVar7;
    if (*(char *)(param_1 + 0x168) == '\0') {
      lVar12 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff,
                               0x53);
      if (0 < lVar12) {
        FUN_130019950((longlong *)(param_1 + 0x80),0);
        return 0;
      }
    }
    else {
      if (*(longlong *)(param_1 + 0x90) == 0) {
        pcVar20 = "";
      }
      else {
        pcVar20 = *(char **)(param_1 + 0x88);
        if (pcVar20 == (char *)0x0) goto switchD_13001a4d7_caseD_2;
      }
      sVar13 = strlen(pcVar20);
      if (sVar13 == 0) {
        *(undefined8 *)(param_1 + 0x90) = 0;
      }
      else {
        FUN_130019d50((longlong *)(param_1 + 0x88),pcVar20,sVar13);
      }
      if (*(longlong *)(param_1 + 0x90) != 0) {
        puVar19 = *(undefined **)(param_1 + 0x88);
      }
      netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar19,0,0x53);
      FUN_130019950((longlong *)(param_1 + 0x80),0x80000007);
    }
    goto switchD_13001a4d7_caseD_2;
  case 8:
    pcVar20 = (char *)*param_3;
    iVar10 = (int)param_3[1];
    _Str = (int *)param_3[2];
    puVar11 = (undefined8 *)param_3[3];
    lVar12 = param_3[4];
    if (pcVar20 == (char *)0x0) {
      FUN_130019d10("HELP\nIn this dialog box the user can select the device.\n\nThe devices represent different microprocessors of the Tricore family.\nThey differ only in their I/O port names.\nThe information about them is\nstored in the configuration file tricore.cfg. The user\ncan modify these files with a simple text editor as he wishes.\n\nENDHELP\nTricore options\n%*\n <Enable register ~t~racker:C>>\n\n  <~S~elect device:B:0:0::>\n  Current device: %q\n\n"
                    ,param_1,param_1 + 0x158,FUN_130019e10);
    }
    else {
      iVar9 = strcmp(pcVar20,"TRICORE_REGISTER_TRACKING");
      if (iVar9 == 0) {
        if (iVar10 != 3) {
          uVar14 = 2;
          goto LAB_13001ab34;
        }
        uVar16 = *(ushort *)(param_1 + 0x158) | 1;
        if (*_Str == 0) {
          uVar16 = *(ushort *)(param_1 + 0x158) & 0xfffe;
        }
        *(ushort *)(param_1 + 0x158) = uVar16;
      }
      else {
        iVar9 = strcmp(pcVar20,"TRICORE_DEVICE");
        if (iVar9 == 0) {
          if (iVar10 != 1) {
            uVar14 = 2;
            goto LAB_13001ab34;
          }
          iVar10 = get_segm_qty();
          if (iVar10 == 0) {
            if ((_Str == (int *)0x0) || (sVar13 = strlen((char *)_Str), sVar13 == 0)) {
              *(undefined8 *)(param_1 + 0x90) = 0;
              *(undefined1 *)(param_1 + 0x168) = 1;
            }
            else {
              FUN_130019d50((longlong *)(param_1 + 0x88),_Str,sVar13);
              *(undefined1 *)(param_1 + 0x168) = 1;
            }
          }
          else {
            FUN_13001b520((longlong *)(param_1 + 0x80),(char *)_Str,0x80000007);
          }
        }
        else {
          iVar9 = strcmp(pcVar20,"TRICORE_IORESP");
          if (iVar9 != 0) {
            uVar14 = 1;
LAB_13001ab34:
            if (puVar11 != (undefined8 *)0x0) {
              *puVar11 = uVar14;
            }
            return 0xffffffffffffffff;
          }
          if (iVar10 != 2) {
            uVar14 = 2;
            goto LAB_13001ab34;
          }
          *(int *)(param_1 + 0xd0) = *_Str;
        }
      }
    }
    if ((char)lVar12 != '\0') {
      local_res10 = (ulonglong)*(ushort *)(param_1 + 0x158);
      netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,&local_res10,8,0x41);
    }
    goto LAB_13001ad31;
  case 10:
    uVar7 = FUN_1300136f0(param_1,*param_3,param_3,param_4);
    uVar15 = (ulonglong)(int)CONCAT62(extraout_var_00,uVar7);
    break;
  case 0xb:
    uVar14 = FUN_130015000(param_1,(longlong *)*param_3);
    uVar15 = 0xffffffffffffffff;
    if ((int)uVar14 != 0) {
      uVar15 = 1;
    }
    break;
  case 0xc:
    FUN_1300191b0(param_1,(longlong *)*param_3);
    goto LAB_13001ad31;
  case 0xd:
    FUN_1300190b0(param_1,(longlong *)*param_3,param_3,param_4);
    goto LAB_13001ad31;
  case 0xe:
    FUN_1300191e0((longlong *)*param_3,param_3[1]);
    goto LAB_13001ad31;
  case 0x11:
    thunk_FUN_1300187d0((longlong *)*param_3);
    goto LAB_13001ad31;
  case 0x12:
    FUN_130018b70((longlong *)*param_3);
    goto LAB_13001ad31;
  case 0x13:
    uVar15 = thunk_FUN_130018bb0((longlong *)*param_3,(undefined1 *)param_3[1],param_3,param_4);
    uVar15 = (uVar15 & 0xff) * 2 - 1;
    break;
  case 0x19:
    lVar12 = *param_3;
    set_default_sreg_value(lVar12,0x20,0xffffffffffffffff);
    set_default_sreg_value(lVar12,0x21,0xffffffffffffffff);
    set_default_sreg_value(lVar12,0x22,0xffffffffffffffff);
    set_default_sreg_value(lVar12,0x23,0xffffffffffffffff);
    set_default_dataseg(*(undefined8 *)(lVar12 + 0x30));
    set_selector(*(undefined8 *)(lVar12 + 0x30),0);
    uVar15 = 0;
    break;
  case 0x20:
    bVar6 = FUN_130016bc0(param_1,*param_3);
    uVar15 = 0xffffffffffffffff;
    if ((int)CONCAT71(extraout_var,bVar6) == 1) {
      uVar15 = 1;
    }
    break;
  case 0x22:
    uVar15 = FUN_130016c00(*param_3);
    uVar15 = (uVar15 & 0xff) * 2 - 1;
    break;
  case 0x23:
    uVar15 = FUN_130016b80(*param_3);
    uVar15 = (uVar15 & 0xff) * 2 - 1;
    break;
  case 0x2e:
    puVar1 = (undefined4 *)*param_3;
    uVar14 = FUN_130017a00();
    *puVar1 = (int)uVar14;
    goto LAB_13001ad31;
  case 0x3c:
    *(undefined4 *)*param_3 = 0;
LAB_13001ad31:
    uVar15 = 1;
    break;
  case 0x3f:
    invalidate_regfinder_cache(param_3[1],*param_3,(int)param_3[2]);
    uVar15 = 0;
    break;
  case 0x41:
    invalidate_regfinder_cache(param_3[1],*param_3,0);
    uVar15 = 0;
    break;
  case 0x53:
    bVar6 = FUN_1300156c0(param_1,(ulonglong *)*param_3,*(longlong *)(param_3[1] + 0x10),
                          *(uint *)(param_3 + 2));
    uVar15 = (ulonglong)bVar6 * 2 - 1;
    break;
  case 0x5e:
    FUN_13001b920(*param_3);
    uVar15 = 0;
    break;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ tricore",0,1);
    uVar15 = 0;
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_130028a48) && (FUN_13001c9e8(&DAT_130028a48), DAT_130028a48 == -1)) {
      _DAT_130028a00 = *(undefined8 *)(param_1 + 0x78);
      _DAT_130028a08 = 0x53;
      _DAT_130028a10 = 0xffffffffffffffff;
      _DAT_130028a18 = *(undefined8 *)(param_1 + 0x78);
      _DAT_130028a20 = 0x241;
      _DAT_130028a28 = 0xffffffffffffffff;
      _DAT_130028a30 = *(undefined8 *)(param_1 + 0x78);
      _DAT_130028a38 = 0x53;
      _DAT_130028a40 = 1;
      _Init_thread_footer(&DAT_130028a48);
    }
    iVar10 = cvt64_node_supval_for_event(param_3,&DAT_130028a00,3);
    uVar15 = (ulonglong)iVar10;
    break;
  case 0x62:
    uVar15 = *(ulonglong *)(param_1 + 0x160);
    break;
  case 99:
    bVar5 = getinf(8);
    if ((bVar5 < 4) && ((code *)(&PTR_FUN_1300224b0)[bVar5] != (code *)0x0)) {
      (*(code *)(&PTR_FUN_1300224b0)[bVar5])(*param_3,param_3[1],param_3[2]);
      goto LAB_13001ad31;
    }
switchD_13001a4d7_caseD_2:
    uVar15 = 0;
  }
  return uVar15;
}

