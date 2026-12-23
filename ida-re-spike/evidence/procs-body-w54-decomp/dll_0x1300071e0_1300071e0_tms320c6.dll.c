// requested: 0x1300071e0
// resolved: FUN_1300071e0 @ 1300071e0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Type propagation algorithm not settling */

longlong FUN_1300071e0(longlong param_1,undefined8 param_2,longlong *param_3)

{
  char *_Str2;
  longlong *plVar1;
  longlong lVar2;
  undefined2 uVar3;
  ushort uVar4;
  int iVar5;
  longlong lVar6;
  undefined8 uVar7;
  undefined1 *puVar8;
  ulonglong uVar9;
  undefined6 extraout_var;
  longlong lVar10;
  undefined8 uVar11;
  uint uVar12;
  undefined **ppuVar13;
  undefined1 auStack_98 [32];
  longlong local_78;
  ushort local_68 [4];
  ulonglong local_60;
  undefined4 local_58;
  undefined1 local_4d [5];
  ulonglong local_48;
  
  local_48 = DAT_130010940 ^ (ulonglong)auStack_98;
  switch(param_2) {
  case 0:
    hook_event_listener(3,param_1 + 0x80,&LPH,0);
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ tms",0,1);
    goto switchD_130007221_caseD_2;
  case 1:
    unhook_event_listener(3,param_1 + 0x80);
    clr_module_data(DAT_130010a60);
    lVar10 = 0;
    break;
  default:
    goto switchD_130007221_caseD_2;
  case 4:
    FUN_130007830(param_1);
    lVar10 = 0;
    break;
  case 5:
    netnode_check(&local_60,"$ tms node",0,0);
    if (local_60 != 0xffffffffffffffff) {
      lVar10 = netnode_supfirst(local_60,0x41);
      if (lVar10 != -1) {
        uVar9 = local_60;
        do {
          lVar6 = netnode_altval(local_60,lVar10,0x41);
          if (lVar6 != 0) {
            if (lVar6 == 1) {
              uVar12 = 3;
            }
            else if (lVar6 == 2) {
              uVar12 = 2;
            }
            else {
              uVar9 = node2ea(lVar6);
              uVar12 = (uint)uVar9 & 1;
              uVar9 = uVar9 & 0xfffffffffffffffe;
            }
            uVar11 = node2ea(lVar10);
            local_58._0_1_ = (undefined1)uVar12;
            puVar8 = (undefined1 *)((longlong)&local_58 + 1);
            if (uVar12 < 2) {
              uVar7 = ea2node(uVar9);
              puVar8 = (undefined1 *)pack_dq((undefined1 *)((longlong)&local_58 + 1),local_4d,uVar7)
              ;
            }
            local_78 = CONCAT44(local_78._4_4_,0x153);
            netnode_supset(*(undefined8 *)(param_1 + 0x78),uVar11,&local_58,
                           (longlong)puVar8 - (longlong)&local_58);
          }
          lVar10 = netnode_supnext(local_60,lVar10,0x41);
        } while (lVar10 != -1);
      }
      netnode_kill(&local_60);
    }
  case 0x56:
    uVar3 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,0x41);
    *(undefined2 *)(param_1 + 0x9a) = uVar3;
    lVar10 = 0;
    break;
  case 8:
    _Str2 = (char *)*param_3;
    plVar1 = (longlong *)param_3[3];
    lVar6 = param_3[4];
    lVar10 = param_3[2];
    lVar2 = param_3[1];
    if (_Str2 == (char *)0x0) {
      local_68[0] = *(ushort *)(param_1 + 0x9a) & 1;
      iVar5 = FUN_130006f60("HELP\nTMS6 specific options\n\n Automatically scale offsets\n\n       If this options is on, IDA will automatically scale offsets.\n       For example,\n\n               STH .D1 A2, *A5++[2]\n\n       will be replaced by\n\n               STH .D1 A2, *A5++(4)\n\nENDHELP\nTMS6 specific options\n <Scale ~o~ffsets:C1>>\n\n"
                            ,local_68,&IMAGE_DOS_HEADER_130000000,param_3);
      if (iVar5 != 0) {
        if ((local_68[0] & 1) == 0) {
          uVar4 = *(ushort *)(param_1 + 0x9a) & 0xfffe;
        }
        else {
          uVar4 = *(ushort *)(param_1 + 0x9a) | 1;
        }
        *(ushort *)(param_1 + 0x9a) = uVar4;
      }
LAB_130007535:
      if ((char)lVar6 != '\0') {
        local_60 = (ulonglong)*(ushort *)(param_1 + 0x9a);
        local_78 = CONCAT44(local_78._4_4_,0x41);
        netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,&local_60,8);
      }
      lVar10 = 1;
    }
    else {
      ppuVar13 = &PTR_s_TMS6_SCALE_OFFSETS_13000d470;
      do {
        iVar5 = strcmp(*ppuVar13,_Str2);
        if (iVar5 == 0) {
          local_78 = param_1;
          lVar10 = cfgopt_t__apply3(ppuVar13,0,(int)lVar2,lVar10);
          if (lVar10 != 0) goto LAB_1300075f0;
          goto LAB_130007535;
        }
        ppuVar13 = ppuVar13 + 5;
      } while (ppuVar13 != (undefined **)"TMS6_SCALE_OFFSETS");
      lVar10 = 1;
LAB_1300075f0:
      if (plVar1 != (longlong *)0x0) {
        *plVar1 = lVar10;
      }
      lVar10 = -1;
    }
    break;
  case 10:
    uVar9 = FUN_130002d90(param_1,*param_3);
    lVar10 = (longlong)(int)uVar9;
    break;
  case 0xb:
    uVar11 = FUN_130004bd0(param_1,(longlong *)*param_3);
    lVar10 = -1;
    if ((int)uVar11 != 0) {
      lVar10 = 1;
    }
    break;
  case 0xc:
    FUN_130005b70((longlong *)*param_3);
    lVar10 = 1;
    break;
  case 0xd:
    FUN_130005a60(param_1,(longlong *)*param_3);
    lVar10 = 1;
    break;
  case 0xe:
    FUN_130006b60((longlong *)*param_3,param_3[1]);
    lVar10 = 1;
    break;
  case 0xf:
    _guard_check_icall();
    lVar10 = 1;
    break;
  case 0x11:
    thunk_FUN_130005d10((longlong *)*param_3);
    lVar10 = 1;
    break;
  case 0x13:
    uVar9 = thunk_FUN_1300063a0((longlong *)*param_3,(undefined8 *)param_3[1],
                                &IMAGE_DOS_HEADER_130000000,param_3);
    lVar10 = (uVar9 & 0xff) * 2 + -1;
    break;
  case 0x14:
    FUN_1300058a0((longlong *)*param_3,(char)param_3[1]);
    lVar10 = 1;
    break;
  case 0x16:
    FUN_1300069e0(param_1,(longlong *)*param_3,(char)param_3[1]);
    lVar10 = 1;
    break;
  case 0x2b:
    uVar3 = FUN_130005730(*param_3);
    lVar10 = (longlong)(int)CONCAT62(extraout_var,uVar3);
    break;
  case 0x5e:
    FUN_130007a80(*param_3);
    lVar10 = 0;
    break;
  case 0x60:
    if ((*(longlong *)(param_1 + 0x78) == *param_3) && ((char)param_3[1] == 'S')) {
      uVar11 = node2ea(param_3[2]);
      FUN_130007710(&local_58,param_1,uVar11);
      FUN_130007870(&local_58,param_1,uVar11);
      return 1;
    }
switchD_130007221_caseD_2:
    lVar10 = 0;
  }
  return lVar10;
}

