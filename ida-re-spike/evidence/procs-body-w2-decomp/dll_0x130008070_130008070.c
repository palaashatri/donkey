// requested: 0x130008070
// resolved: FUN_130008070 @ 130008070


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong FUN_130008070(longlong param_1,longlong param_2,longlong *param_3,undefined8 param_4)

{
  char *_Str1;
  undefined8 *puVar1;
  int *piVar2;
  uint *puVar3;
  byte bVar4;
  bool bVar5;
  ushort uVar6;
  undefined2 uVar7;
  undefined4 uVar8;
  int iVar9;
  uint uVar10;
  undefined4 *puVar11;
  undefined7 extraout_var;
  undefined6 extraout_var_01;
  undefined7 extraout_var_00;
  undefined6 extraout_var_02;
  undefined8 uVar12;
  ulonglong uVar13;
  longlong lVar14;
  ushort uVar15;
  undefined **ppuVar16;
  int *piVar17;
  ulonglong local_res10;
  
  if (0x7d4 < param_2) {
    if (0x7e0 < param_2) {
      if (param_2 == 0x7e4) {
        *(undefined8 *)(*param_3 + 8) = 0xffffffffffffffcc;
        return 1;
      }
      if (param_2 != 0xbb9) {
        return 0;
      }
      lVar14 = -1;
      if ((*(byte *)(param_1 + 0x98) & 2) != 0) {
        lVar14 = 1;
      }
      return lVar14;
    }
    if (param_2 == 0x7e0) {
      FUN_130005160();
      return 1;
    }
    if (param_2 == 0x7d6) {
      return 0;
    }
    if (param_2 == 0x7d9) {
      uVar13 = FUN_1300036c0((longlong *)*param_3);
      return (uVar13 & 0xff) * 2 + -1;
    }
    if (param_2 == 0x7df) {
      puVar3 = (uint *)*param_3;
      uVar10 = FUN_130005190(param_3[1],(longlong *)param_3[2]);
      *puVar3 = uVar10;
      return 1;
    }
    return 0;
  }
  if (param_2 == 0x7d4) {
    piVar2 = (int *)*param_3;
    if ((int)param_3[1] == 0x70) {
      *piVar2 = 2;
      piVar17 = &DAT_13000e800;
      if (*(longlong *)(piVar2 + 2) != 0) {
        piVar2[4] = 0;
        piVar2[5] = 0;
        qfree();
        piVar2[2] = 0;
        piVar2[3] = 0;
        piVar2[6] = 0;
        piVar2[7] = 0;
      }
      do {
        iVar9 = *piVar17;
        piVar17 = piVar17 + 1;
        if (*(ulonglong *)(piVar2 + 6) < *(longlong *)(piVar2 + 4) + 1U) {
          uVar12 = qvector_reserve(piVar2 + 2,*(undefined8 *)(piVar2 + 2),
                                   *(longlong *)(piVar2 + 4) + 1U,4);
          *(undefined8 *)(piVar2 + 2) = uVar12;
        }
        *(int *)(*(longlong *)(piVar2 + 2) + *(longlong *)(piVar2 + 4) * 4) = iVar9;
        *(longlong *)(piVar2 + 4) = *(longlong *)(piVar2 + 4) + 1;
      } while (*piVar17 != -1);
    }
    else {
      if (((int)param_3[1] - 0x80U & 0xffffffef) != 0) {
        return 0;
      }
      *piVar2 = 0;
      if (*(longlong *)(piVar2 + 2) != 0) {
        piVar2[4] = 0;
        piVar2[5] = 0;
        qfree();
        piVar2[2] = 0;
        piVar2[3] = 0;
        piVar2[6] = 0;
        piVar2[7] = 0;
      }
    }
    if (*(longlong *)(piVar2 + 8) != 0) {
      piVar2[10] = 0;
      piVar2[0xb] = 0;
      qfree();
      piVar2[8] = 0;
      piVar2[9] = 0;
      piVar2[0xc] = 0;
      piVar2[0xd] = 0;
    }
    piVar2[1] = piVar2[4];
    if ((*piVar2 == 2) || ((*piVar2 - 4U & 0xfffffffd) == 0)) {
      piVar2[1] = piVar2[4] + piVar2[10];
      return 1;
    }
    return 1;
  }
  switch(param_2) {
  case 0:
    netnode_check(param_1 + 0x78,"$ hppa",0,1);
    setinf_flag(3,0x20,1);
    read_ioports(param_1 + 0x80,0,"hpux.cfg",0);
    if (*(longlong *)(param_1 + 0xa8) != 0) {
      return 0;
    }
    puVar11 = (undefined4 *)FUN_130009298(0x80);
    if (puVar11 == (undefined4 *)0x0) {
      puVar11 = (undefined4 *)0x0;
    }
    else {
      *puVar11 = 0x38;
      *(undefined **)(puVar11 + 2) = &DAT_13000d2d0;
      *(code **)(puVar11 + 10) = FUN_130007f00;
      *(code **)(puVar11 + 0xc) = FUN_130007f50;
      *(undefined **)(puVar11 + 0x10) = &DAT_13000d338;
      *(code **)(puVar11 + 0x18) = FUN_130008a40;
      *(code **)(puVar11 + 0x1a) = FUN_130008ac0;
      puVar11[4] = 6;
      puVar11[5] = 4;
      puVar11[6] = 0x40;
      *(undefined8 *)(puVar11 + 8) = 0;
      puVar11[0xe] = 0x38;
      puVar11[0x12] = 6;
      puVar11[0x13] = 4;
      puVar11[0x14] = 0x40;
      *(undefined8 *)(puVar11 + 0x16) = 0;
      *(undefined8 *)(puVar11 + 0x1c) = 0;
      puVar11[0x1e] = 0;
    }
    *(undefined4 **)(param_1 + 0xa8) = puVar11;
    uVar7 = register_custom_fixup(puVar11);
    *(undefined2 *)(*(longlong *)(param_1 + 0xa8) + 0x70) = uVar7;
    uVar7 = register_custom_fixup(*(longlong *)(param_1 + 0xa8) + 0x38);
    *(undefined2 *)(*(longlong *)(param_1 + 0xa8) + 0x72) = uVar7;
    uVar8 = register_custom_refinfo(&DAT_13000d298);
    *(undefined4 *)(*(longlong *)(param_1 + 0xa8) + 0x74) = uVar8;
    uVar8 = register_custom_refinfo(&DAT_13000d300);
    *(undefined4 *)(*(longlong *)(param_1 + 0xa8) + 0x78) = uVar8;
    *(uint *)(*(longlong *)(param_1 + 0xa8) + 0x18) =
         *(uint *)(*(longlong *)(param_1 + 0xa8) + 0x74) | 0x40;
    *(uint *)(*(longlong *)(param_1 + 0xa8) + 0x50) =
         *(uint *)(*(longlong *)(param_1 + 0xa8) + 0x78) | 0x40;
    return 0;
  case 1:
    if (*(longlong *)(param_1 + 0xa8) != 0) {
      *(undefined4 *)(*(longlong *)(param_1 + 0xa8) + 0x18) = 0x40;
      *(undefined4 *)(*(longlong *)(param_1 + 0xa8) + 0x50) = 0x40;
      unregister_custom_refinfo(*(undefined4 *)(*(longlong *)(param_1 + 0xa8) + 0x78));
      unregister_custom_refinfo(*(undefined4 *)(*(longlong *)(param_1 + 0xa8) + 0x74));
      unregister_custom_fixup(*(undefined2 *)(*(longlong *)(param_1 + 0xa8) + 0x72));
      unregister_custom_fixup(*(undefined2 *)(*(longlong *)(param_1 + 0xa8) + 0x70));
      free(*(void **)(param_1 + 0xa8));
      *(undefined8 *)(param_1 + 0xa8) = 0;
    }
    if (*(longlong *)(param_1 + 0x80) != 0) {
      FUN_130008b30((longlong *)(param_1 + 0x80),0);
      qfree(*(undefined8 *)(param_1 + 0x80));
      *(undefined8 *)(param_1 + 0x80) = 0;
      *(undefined8 *)(param_1 + 0x90) = 0;
    }
    clr_module_data(DAT_1300111e0);
    return 0;
  default:
    return 0;
  case 4:
    ppuVar16 = &PTR_DAT_13000dc40;
    if ((*(byte *)(param_1 + 0x98) & 4) == 0) {
      ppuVar16 = &PTR_DAT_13000d360;
    }
    *(undefined ***)(*(longlong *)(param_1 + 0x10) + 0x38) = ppuVar16;
    local_res10 = (ulonglong)*(ushort *)(param_1 + 0x98);
    netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,&local_res10,8,0x41);
    goto LAB_13000835c;
  case 5:
  case 0x56:
    uVar6 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,0x41);
    *(ushort *)(param_1 + 0x98) = uVar6;
    ppuVar16 = &PTR_DAT_13000dc40;
    if ((uVar6 & 4) == 0) {
      ppuVar16 = &PTR_DAT_13000d360;
    }
    *(undefined ***)(*(longlong *)(param_1 + 0x10) + 0x38) = ppuVar16;
LAB_13000835c:
    FUN_130008c70(param_1);
    return 0;
  case 8:
    _Str1 = (char *)*param_3;
    piVar2 = (int *)param_3[2];
    puVar1 = (undefined8 *)param_3[3];
    lVar14 = param_3[4];
    if (_Str1 == (char *)0x0) {
      FUN_130007e10("HELP\nHP PA-RISC specific options\n\n Simplify instructions\n\n       If this option is on, IDA will simplify instructions and replace\n       them by clearer pseudo-instructions\n       For example,\n\n               or      0, 0, 0\n\n       will be replaced by\n\n               nop\n\n PSW bit W is on\n\n       If this option is on, IDA will disassemble instructions as if\n       PSW W bit is on, i.e. addresses are treated as 64bit. In fact,\n       IDA still will truncate them to 32 bit, but this option changes\n       disassembly of load/store instructions.\n\n Use mnemonic register names\n\n       If checked, IDA will use mnemonic names of the registers:\n         %r26:  %arg0\n         %r25:  %arg1\n         %r24:  %arg2\n         %r23:  %arg3\n         %r28:  %ret0\n\n\nENDHELP\nHPPA specific options\n\n <~S~implify instructions:C>\n <PSW bit W is on (for 64-bit):C>\n <Use ~m~nemonic register names:C>>\n\n\n"
                    ,param_1 + 0x98,&IMAGE_DOS_HEADER_130000000,param_4);
    }
    else {
      if ((int)param_3[1] != 3) {
        uVar12 = 2;
LAB_13000869d:
        if (puVar1 != (undefined8 *)0x0) {
          *puVar1 = uVar12;
        }
        return -1;
      }
      iVar9 = strcmp(_Str1,"HPPA_SIMPLIFY");
      if (iVar9 == 0) {
        uVar6 = *(ushort *)(param_1 + 0x98);
        uVar15 = uVar6 | 1;
        if (*piVar2 == 0) {
          uVar15 = uVar6 & 0xfffe;
        }
        *(ushort *)(param_1 + 0x98) = uVar15;
      }
      else {
        iVar9 = strcmp(_Str1,"HPPA_MNEMONIC");
        if (iVar9 == 0) {
          uVar6 = *(ushort *)(param_1 + 0x98);
          uVar15 = uVar6 | 4;
          if (*piVar2 == 0) {
            uVar15 = uVar6 & 0xfffb;
          }
          *(ushort *)(param_1 + 0x98) = uVar15;
        }
        else {
          iVar9 = strcmp(_Str1,"HPPA_PSW_W");
          if (iVar9 != 0) {
            uVar12 = 1;
            goto LAB_13000869d;
          }
          uVar6 = *(ushort *)(param_1 + 0x98);
          if (*piVar2 == 0) {
            uVar6 = uVar6 & 0xfffd;
          }
          else {
            uVar6 = uVar6 | 2;
          }
          *(ushort *)(param_1 + 0x98) = uVar6;
        }
      }
    }
    ppuVar16 = &PTR_DAT_13000dc40;
    if ((*(byte *)(param_1 + 0x98) & 4) == 0) {
      ppuVar16 = &PTR_DAT_13000d360;
    }
    *(undefined ***)(*(longlong *)(param_1 + 0x10) + 0x38) = ppuVar16;
    if ((char)lVar14 != '\0') {
      local_res10 = (ulonglong)*(ushort *)(param_1 + 0x98);
      netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,&local_res10,8,0x41);
    }
    break;
  case 10:
    uVar7 = FUN_130001010(param_1,*param_3);
    return (longlong)(int)CONCAT62(extraout_var_01,uVar7);
  case 0xb:
    uVar12 = FUN_130003cb0(param_1,*param_3);
    lVar14 = -1;
    if ((int)uVar12 != 0) {
      lVar14 = 1;
    }
    return lVar14;
  case 0xc:
    FUN_130007080((longlong *)*param_3);
    break;
  case 0xd:
    FUN_130006fa0(param_1,(longlong *)*param_3);
    break;
  case 0xe:
    FUN_1300070a0(param_1,(longlong *)*param_3,param_3[1]);
    break;
  case 0xf:
    _guard_check_icall();
    break;
  case 0x10:
    FUN_130006eb0(param_1,(longlong *)*param_3);
    break;
  case 0x11:
    thunk_FUN_130007490((longlong *)*param_3);
    break;
  case 0x12:
    FUN_1300076e0((longlong *)*param_3);
    break;
  case 0x13:
    uVar13 = thunk_FUN_130007780((longlong *)*param_3,param_3[1]);
    return (uVar13 & 0xff) * 2 + -1;
  case 0x19:
    *(undefined8 *)
     (*param_3 + 0x38 + (longlong)(0x8f - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) * 8) = 0;
    return 0;
  case 0x20:
    bVar5 = FUN_130004910(*param_3);
    lVar14 = -1;
    if ((int)CONCAT71(extraout_var,bVar5) == 1) {
      lVar14 = 1;
    }
    return lVar14;
  case 0x24:
    uVar12 = FUN_130004470();
    return (longlong)(int)uVar12;
  case 0x25:
    bVar4 = FUN_1300047c0(*param_3);
    return (ulonglong)bVar4 * 2 + -1;
  case 0x2b:
    uVar7 = FUN_130005450(*param_3);
    return (longlong)(int)CONCAT62(extraout_var_02,uVar7);
  case 0x2e:
    puVar11 = (undefined4 *)*param_3;
    bVar5 = FUN_130004960(param_3[1],param_3[2]);
    *puVar11 = (int)CONCAT71(extraout_var_00,bVar5);
    break;
  case 0x3b:
    FUN_1300038b0(param_1,(longlong *)*param_3);
    break;
  case 0x3c:
    puVar11 = (undefined4 *)*param_3;
    uVar12 = FUN_130004470();
    *puVar11 = (int)uVar12;
    break;
  case 0x5e:
    FUN_130008da0(*param_3);
    return 0;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ hppa",0,1);
    return 0;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_130011200) && (FUN_13000937c(&DAT_130011200), DAT_130011200 == -1)) {
      _DAT_1300111e8 = *(undefined8 *)(param_1 + 0x78);
      _DAT_1300111f8 = 0xffffffffffffffff;
      _DAT_1300111f0 = 0x241;
      _Init_thread_footer(&DAT_130011200);
    }
    iVar9 = cvt64_node_supval_for_event(param_3,&DAT_1300111e8,1);
    return (longlong)iVar9;
  }
  return 1;
}

