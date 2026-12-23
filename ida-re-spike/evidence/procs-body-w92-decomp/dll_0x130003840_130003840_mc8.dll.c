// requested: 0x130003840
// resolved: FUN_130003840 @ 130003840


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong FUN_130003840(longlong param_1,longlong param_2,longlong *param_3,undefined1 *param_4)

{
  short sVar1;
  code *pcVar2;
  char *pcVar3;
  longlong lVar4;
  byte bVar5;
  undefined4 uVar6;
  int iVar7;
  longlong lVar8;
  size_t _Size;
  char *pcVar9;
  longlong lVar10;
  undefined8 uVar11;
  ulonglong uVar12;
  undefined8 *puVar13;
  char *_Str1;
  uint uVar14;
  undefined4 *puVar15;
  uint uVar16;
  undefined1 auStack_98 [32];
  undefined4 local_78;
  char *local_68;
  longlong local_60;
  undefined8 local_58;
  code *local_50;
  undefined4 uStack_48;
  uint uStack_44;
  ulonglong local_40;
  
  local_40 = DAT_13000ca00 ^ (ulonglong)auStack_98;
  uVar12 = 0;
  if (param_2 < 0xbb9) {
    if (param_2 == 3000) {
      *(uint *)(param_1 + 0xbb0) = *(uint *)(param_1 + 0xbb0) | 1;
      local_50 = (code *)(ulonglong)*(uint *)(param_1 + 0xbb0);
      local_78 = 0x41;
      netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,&local_50,8);
    }
    else {
      switch(param_2) {
      case 0:
        setinf_flag(3,0x20,0x130000001);
        netnode_check(param_1 + 0x78,"$ mc68xx",0,1);
        *(longlong *)(*(longlong *)(param_1 + 0x10) + 0x18) = param_1 + 0x118;
        *(longlong *)(*(longlong *)(param_1 + 0x10) + 0x20) = param_1 + 0x170;
        *(longlong *)(*(longlong *)(param_1 + 0x10) + 0x38) = param_1 + 0x1c8;
        *(longlong *)(*(longlong *)(param_1 + 0x10) + 0x70) = param_1 + 0x268;
        break;
      case 1:
        clr_module_data(DAT_13000ca80);
        break;
      case 2:
        if (*(int *)(param_1 + 0x110) < (int)*param_3) {
          if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
            interr(0x27cb);
          }
          pcVar2 = (code *)swi(3);
          uVar12 = (*pcVar2)();
          return uVar12;
        }
        *(undefined4 *)(param_1 + 0xe0) =
             *(undefined4 *)(param_1 + 0xe4 + (longlong)(int)*param_3 * 4);
        break;
      case 3:
        if (*(int *)(param_1 + 0x110) == 10) {
          switch(*(int *)(param_1 + 0xe0)) {
          case 1:
            local_50 = FUN_130005b70;
            *(code **)(param_1 + 3000) = FUN_130005b70;
            *(ulonglong *)(param_1 + 0xbc0) = (ulonglong)uStack_44 << 0x20;
            *(undefined **)(*(longlong *)(param_1 + 0x10) + 0x60) = &DAT_130009e78;
            *(undefined4 *)(*(longlong *)(param_1 + 0x10) + 0x44) = 0x11;
            *(longlong *)(*(longlong *)(param_1 + 0x10) + 0x38) = param_1 + 0x1c8;
            *(undefined **)(param_1 + 0x250) = &DAT_1300089f4;
            *(char **)(param_1 + 0x220) = "dp.unused";
            *(undefined1 *)(param_1 + 0xbab) = 0x11;
            uVar14 = 0;
            uVar16 = 1;
            break;
          case 2:
          case 3:
          case 4:
            local_50 = FUN_130004c00;
            *(code **)(param_1 + 3000) = FUN_130004c00;
            *(ulonglong *)(param_1 + 0xbc0) = (ulonglong)uStack_44 << 0x20;
            if (*(int *)(param_1 + 0xe0) == 3) {
              *(undefined4 *)(*(longlong *)(param_1 + 0x10) + 0x44) = 0x11;
            }
            uVar14 = 1;
            uVar16 = 4;
            break;
          case 5:
          case 6:
          case 7:
          case 8:
          case 9:
          case 10:
            local_50 = FUN_130005460;
            *(code **)(param_1 + 3000) = FUN_130005460;
            *(ulonglong *)(param_1 + 0xbc0) = (ulonglong)uStack_44 << 0x20;
            *(undefined **)(*(longlong *)(param_1 + 0x10) + 0x60) = &DAT_130009eb0;
            uVar14 = 4;
            uVar16 = 0xb;
            break;
          default:
            if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
              interr(0x27cc);
            }
            pcVar2 = (code *)swi(3);
            uVar12 = (*pcVar2)();
            return uVar12;
          }
          uStack_48 = 0;
          *(longlong *)(*(longlong *)(param_1 + 0x10) + 0x18) = param_1 + 0x118;
          *(longlong *)(*(longlong *)(param_1 + 0x10) + 0x20) = param_1 + 0x170;
          uVar12 = (ulonglong)uVar14;
          lVar10 = uVar16 - uVar12;
          if (0 < lVar10) {
            puVar15 = (undefined4 *)(param_1 + 0xe4);
            puVar13 = (undefined8 *)(param_1 + 0x170 + uVar12 * 8);
            lVar8 = lVar10;
            do {
              *puVar15 = puVar15[uVar12];
              puVar13[-0xb - uVar12] = puVar13[-0xb];
              puVar13[-uVar12] = *puVar13;
              puVar15 = puVar15 + 1;
              puVar13 = puVar13 + 1;
              lVar8 = lVar8 + -1;
            } while (lVar8 != 0);
          }
          *(undefined4 *)(param_1 + 0xe4 + lVar10 * 4) = 0;
          *(undefined8 *)(param_1 + 0x118 + lVar10 * 8) = 0;
          *(undefined8 *)(param_1 + 0x170 + lVar10 * 8) = 0;
          *(uint *)(param_1 + 0x110) = (uVar16 - uVar14) + -1;
        }
        FUN_130004700(param_1,(int)*param_3);
        break;
      case 4:
        FUN_1300047f0(param_1,7);
        FUN_1300046c0(param_1);
        break;
      case 8:
        if (*param_3 == 0) {
          FUN_1300047f0(param_1,5);
          return 1;
        }
        if ((undefined8 *)param_3[3] != (undefined8 *)0x0) {
          *(undefined8 *)param_3[3] = 1;
        }
        return 0xffffffffffffffff;
      case 10:
        iVar7 = FUN_130001010(param_1,*param_3);
        return (longlong)iVar7;
      case 0xb:
        uVar11 = FUN_130001580(param_1,*param_3);
        uVar12 = 0xffffffffffffffff;
        if ((int)uVar11 != 0) {
          uVar12 = 1;
        }
        return uVar12;
      case 0xc:
        FUN_130001e40(param_1,(longlong *)*param_3);
        return 1;
      case 0xd:
        FUN_130001d30(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
        return 1;
      case 0xe:
        FUN_130001f50(param_1,(longlong *)*param_3,param_3[1]);
        return 1;
      case 0x10:
        FUN_130001b70(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
        return 1;
      case 0x11:
        FUN_1300024f0((longlong *)*param_3);
        return 1;
      case 0x12:
        FUN_130002610((longlong *)*param_3);
        return 1;
      case 0x13:
        uVar12 = thunk_FUN_130002640((longlong *)*param_3,(longlong *)param_3[1],
                                     &IMAGE_DOS_HEADER_130000000,param_4);
        return (uVar12 & 0xff) * 2 - 1;
      case 0x19:
        if (*(int *)(*(longlong *)(param_1 + 0x10) + 0x44) == 0x11) {
          *(undefined8 *)(*param_3 + 0x38) = 0;
        }
        break;
      case 0x23:
        sVar1 = *(short *)(*param_3 + 0x18);
        if (sVar1 == 0x5c) {
          return (ulonglong)(*(ushort *)(*param_3 + 0x2e) >> 7 & 1);
        }
        if (((sVar1 == 100) || (sVar1 == 0x65)) || (sVar1 == 0x91)) {
          return 1;
        }
        break;
      case 0x26:
        if (*(short *)(*param_3 + 0x18) == 0x43) {
          if (*(char *)(*param_3 + 0x29) != '\a') {
            uVar12 = 2;
          }
          return uVar12;
        }
        break;
      case 0x56:
        lVar10 = *(longlong *)(param_1 + 0x10);
        lVar8 = getinf_buf(1,&local_50,0x10);
        if (lVar8 == 0) {
          local_50 = (code *)((ulonglong)local_50 & 0xffffffffffffff00);
        }
        local_68 = (char *)0x0;
        local_60 = 0;
        local_58 = 0;
        _Size = strlen((char *)&local_50);
        lVar8 = _Size + 1;
        pcVar9 = (char *)0x0;
        if (lVar8 != 0) {
          pcVar9 = (char *)qvector_reserve(&local_68,0,lVar8,1);
          local_68 = pcVar9;
        }
        local_60 = lVar8;
        memmove(pcVar9,&local_50,_Size);
        lVar4 = local_60;
        pcVar3 = local_68;
        local_68[_Size] = '\0';
        lVar8 = 0;
        puVar13 = *(undefined8 **)(lVar10 + 0x18);
        pcVar9 = (char *)*puVar13;
        while( true ) {
          if (pcVar9 == (char *)0x0) {
            if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
              interr(0x2860);
            }
            pcVar2 = (code *)swi(3);
            uVar12 = (*pcVar2)();
            return uVar12;
          }
          if (*pcVar9 == '-') {
            pcVar9 = pcVar9 + 1;
          }
          _Str1 = "";
          if (lVar4 != 0) {
            _Str1 = pcVar3;
          }
          iVar7 = strcmp(_Str1,pcVar9);
          if (iVar7 == 0) break;
          lVar8 = lVar8 + 1;
          pcVar9 = (char *)puVar13[lVar8];
        }
        if (pcVar3 != (char *)0x0) {
          local_60 = 0;
          qfree(pcVar3);
        }
        *(undefined4 *)(param_1 + 0xe0) = *(undefined4 *)(param_1 + 0xe4 + (longlong)(int)lVar8 * 4)
        ;
        bVar5 = getinf(8);
        FUN_130004700(param_1,(uint)bVar5);
      case 5:
        uVar6 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,0x41);
        *(undefined4 *)(param_1 + 0xbb0) = uVar6;
        lVar10 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff
                                 ,0x53);
        if (0 < lVar10) {
          FUN_130003460((longlong *)(param_1 + 0x80),0);
        }
        if ((param_2 == 5) &&
           (netnode_check(&local_50,"$ flex",0,0), local_50 != (code *)0xffffffffffffffff)) {
          *(uint *)(param_1 + 0xbb0) = *(uint *)(param_1 + 0xbb0) | 1;
          FUN_1300046c0(param_1);
          netnode_check(&local_50,"$ flex",0,0);
          netnode_kill(&local_50);
        }
        break;
      case 0x5e:
        FUN_130006290(*param_3);
        break;
      case 0x5f:
        netnode_check(param_1 + 0x78,"$ mc68xx",0,1);
        break;
      case 0x60:
        if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8)
                     + 4) < DAT_13000cab8) && (FUN_1300067d0(&DAT_13000cab8), DAT_13000cab8 == -1))
        {
          _DAT_13000ca88 = *(undefined8 *)(param_1 + 0x78);
          _DAT_13000ca90 = 0x53;
          _DAT_13000ca98 = 0xffffffffffffffff;
          _DAT_13000caa0 = *(undefined8 *)(param_1 + 0x78);
          _DAT_13000caa8 = 0x241;
          _DAT_13000cab0 = 0xffffffffffffffff;
          _Init_thread_footer(&DAT_13000cab8);
        }
        iVar7 = cvt64_node_supval_for_event(param_3,&DAT_13000ca88,2);
        return (longlong)iVar7;
      }
    }
  }
  return 0;
}

