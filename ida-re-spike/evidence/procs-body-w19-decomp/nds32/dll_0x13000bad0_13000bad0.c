// requested: 0x13000bad0
// resolved: FUN_13000bad0 @ 13000bad0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_13000bad0(longlong param_1,longlong param_2,longlong *param_3)

{
  ushort uVar1;
  undefined4 *puVar2;
  longlong *plVar3;
  char cVar4;
  short sVar5;
  int iVar6;
  uint uVar7;
  longlong lVar8;
  undefined8 *puVar9;
  undefined8 uVar10;
  ulonglong uVar11;
  longlong *plVar12;
  longlong lVar13;
  char *pcVar14;
  undefined1 auStack_228 [32];
  undefined4 uStack_208;
  longlong *plStack_1f8;
  ulonglong uStack_1f0;
  undefined8 uStack_1e8;
  char cStack_1e0;
  longlong lStack_1d8;
  ulonglong uStack_1d0;
  ulonglong uStack_1c8;
  undefined1 auStack_1b8 [24];
  short sStack_1a0;
  char cStack_18f;
  short sStack_18a;
  char cStack_167;
  short sStack_162;
  longlong lStack_158;
  ulonglong uStack_48;
  
  uStack_48 = _DAT_130020240 ^ (ulonglong)auStack_228;
  if (0x7d4 < param_2) {
    if (param_2 == 0x7d8) {
      FUN_13000edd0(param_1,*param_3,param_3[1],(int)param_3[2]);
      goto code_r0x00013000c6da;
    }
    if (param_2 == 0x7d9) {
      FUN_13000ec20(param_1,*param_3);
      goto code_r0x00013000c6da;
    }
    if (param_2 == 0x7da) {
      func_0x00013000ef80(param_1,*param_3,param_3[1],(int)param_3[3]);
      goto code_r0x00013000c6da;
    }
    goto code_r0x00013000bb83;
  }
  if (param_2 == 0x7d4) {
    FUN_13000ef90(param_1,*param_3,(int)param_3[1]);
    goto code_r0x00013000c6da;
  }
  switch(param_2) {
  case 0:
    func_0x000130014325(param_1 + 0x78,&UNK_13001ae40,0,1);
    uVar10 = FUN_130012550(param_1);
    *(undefined8 *)(param_1 + 0x88) = uVar10;
    func_0x00013001436d(3,param_1 + 0x90,&LPH,0);
    goto code_r0x00013000bb83;
  case 1:
    func_0x000130014373(3,param_1 + 0x90);
    puVar9 = *(undefined8 **)(param_1 + 0x88);
    if (puVar9 != (undefined8 *)0x0) {
      (**(code **)*puVar9)(puVar9,1);
    }
    *(undefined8 *)(param_1 + 0x88) = 0;
    func_0x000130014397(uRam0000000130020360);
    break;
  default:
    goto code_r0x00013000bb83;
  case 4:
    lVar13 = func_0x000130014229(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffe,0x41);
    if (lVar13 != 0) {
      *(longlong *)(param_1 + 0x80) = lVar13 + -1;
      func_0x0001300143b5(0,0x22);
      func_0x0001300143bb(0xffffffffffffffff,0xffffffffffffffff,0);
    }
    lVar13 = func_0x000130014229(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffd,0x41);
    if (lVar13 != 0) {
      *(longlong *)(param_1 + 0xb0) = lVar13 + -1;
      func_0x0001300143b5(0,0x23);
    }
    func_0x00013001431f(0x3b,4);
    func_0x00013001431f(0x3c,1);
    func_0x00013001431f(0x3d,4);
    func_0x00013001431f(0x3f,2);
    func_0x00013001431f(0x40,4);
    func_0x00013001431f(0x41,8);
    func_0x00013001431f(0x3e,4);
    uStack_1c8 = func_0x00013001439d();
    uVar11 = 0;
    if (uStack_1c8 != 0) {
      do {
        lVar13 = func_0x0001300143a3(uVar11);
        if (lVar13 != -1) {
          lVar8 = func_0x0001300143a9(uVar11);
          plStack_1f8 = (longlong *)0x0;
          uStack_1f0 = 0;
          uStack_1e8 = 0;
          if (lVar8 != 0) {
            lStack_1d8 = func_0x0001300155e8(lVar8);
            uStack_1d0 = lStack_1d8 + 1;
            plVar12 = (longlong *)0x0;
            if (uStack_1d0 != 0) {
              plVar12 = (longlong *)func_0x000130014223(&plStack_1f8,0,uStack_1d0,1);
              plStack_1f8 = plVar12;
            }
            uStack_1f0 = uStack_1d0;
            func_0x0001300155b2(plVar12,lVar8,lStack_1d8);
            *(undefined1 *)((longlong)plStack_1f8 + lStack_1d8) = 0;
          }
          if (1 < uStack_1f0) {
            plVar12 = (longlong *)&UNK_1300166a0;
            if (uStack_1f0 != 0) {
              plVar12 = plStack_1f8;
            }
            lVar8 = func_0x0001300155b8(plVar12,&UNK_13001ae48);
            if (((lVar8 == 0) || (lVar8 - (longlong)plVar12 == -1)) &&
               ((lVar8 = func_0x00013001423b(lVar13), lVar8 != 0 &&
                (((*(byte *)(lVar8 + 0x2a) & 1) != 0 &&
                 (uVar7 = func_0x000130014247(lVar13,0), (uVar7 & 0x600) != 0x600)))))) {
              func_0x000130001000(auStack_1b8);
              iVar6 = func_0x000130014205(auStack_1b8,lVar13);
              if ((0 < iVar6) && (iVar6 = func_0x000130007af0(param_1,auStack_1b8), 0x31 < iVar6)) {
                func_0x000130014259(lVar13,0,1,0);
                func_0x0001300142b3(lVar13,0);
                func_0x0001300142cb(lVar13,lVar13 + 1,0x14);
                FUN_13000ab50(lVar13,0xffffffffffffffff);
              }
            }
          }
          if (plStack_1f8 != (longlong *)0x0) {
            uStack_1f0 = 0;
            func_0x000130014217();
          }
        }
        uVar11 = uVar11 + 1;
      } while (uVar11 < uStack_1c8);
    }
    FUN_13000c930(param_1);
    break;
  case 5:
    goto code_r0x00013000be7e;
  case 8:
    plVar12 = (longlong *)param_3[3];
    uStack_208 = CONCAT31(uStack_208._1_3_,(char)param_3[4]);
    lVar13 = FUN_13000c9a0(param_1,*param_3,(int)param_3[1],param_3[2]);
    if (lVar13 != 0) {
      if (plVar12 != (longlong *)0x0) {
        *plVar12 = lVar13;
      }
      break;
    }
    goto code_r0x00013000bf7a;
  case 10:
    FUN_1300011a0(param_1,*param_3);
    break;
  case 0xb:
    FUN_130005990(param_1,*param_3);
    break;
  case 0xc:
    func_0x000130008da0(param_1,*param_3);
    goto code_r0x00013000bf7a;
  case 0xd:
    FUN_130008300(param_1,*param_3);
    break;
  case 0xe:
    FUN_13000a8e0(param_1,*param_3,param_3[1]);
    break;
  case 0x11:
    FUN_130008dc0(param_1,*param_3);
    break;
  case 0x13:
    FUN_130009840(param_1,*param_3,param_3[1]);
    break;
  case 0x1b:
    lVar13 = *param_3;
    uVar11 = func_0x000130014247(lVar13,0);
    if ((uVar11 & 0x600) == 0) {
      iVar6 = FUN_130007be0(lVar13);
      if ((iVar6 != 0) && ((uVar11 >> 0xc & 1) == 0)) {
        cVar4 = func_0x000130014355(lVar13,(longlong)iVar6,0);
        if (cVar4 != '\0') break;
        if (iVar6 == 2) {
          sVar5 = func_0x0001300141f9(lVar13);
          if (sVar5 == 0x92) {
            func_0x0001300142b3(lVar13,0);
            break;
          }
        }
        else if ((iVar6 == 4) && (iVar6 = func_0x000130014253(lVar13), iVar6 == 0x920092)) {
          func_0x0001300142b3(lVar13,0);
          break;
        }
      }
      func_0x000130001000(auStack_1b8);
      iVar6 = func_0x000130014205(auStack_1b8,lVar13);
      if ((((iVar6 < 1) || (iVar6 = FUN_1300078b0(param_1,auStack_1b8,1), iVar6 == 0)) ||
          (iVar6 = func_0x000130007af0(param_1,auStack_1b8), iVar6 < 0x5a)) ||
         (iVar6 = func_0x0001300142b3(lVar13,0), iVar6 < 1)) goto code_r0x00013000bb83;
      FUN_13000ab50(lVar13,0xffffffffffffffff);
    }
    func_0x00013001434f(lVar13);
    break;
  case 0x1c:
    func_0x00013001432b(*(undefined8 *)(param_1 + 0x78),*param_3,0x164);
    break;
  case 0x20:
    FUN_1300078b0(param_1,*param_3,(int)param_3[1]);
    break;
  case 0x22:
    break;
  case 0x23:
    break;
  case 0x24:
    func_0x000130007af0(param_1,*param_3);
    break;
  case 0x25:
    break;
  case 0x26:
    uVar1 = *(ushort *)(*param_3 + 0x18);
    if (uVar1 < 0x1dc) {
      if (uVar1 != 0x1db) {
        switch(uVar1) {
        case 0x5f:
        case 0x66:
        case 0x67:
        case 0x68:
        case 0x69:
        case 0x6a:
        case 0x6b:
        case 0x6c:
        case 0x6d:
        case 0x78:
        case 0x79:
          break;
        default:
          goto code_r0x00013000bb83;
        case 0x61:
        case 0x65:
          goto code_r0x00013000c6da;
        }
      }
    }
    else if (((uVar1 != 0x1dc) && (uVar1 != 0x1dd)) && (uVar1 != 0x1de)) break;
code_r0x00013000bf7a:
    break;
  case 0x2b:
    lVar13 = *param_3;
    iVar6 = FUN_130007be0(lVar13);
    if (iVar6 != 0) break;
    func_0x000130001000(auStack_1b8);
    iVar6 = func_0x000130014205(auStack_1b8,lVar13);
    if ((0 < iVar6) &&
       ((sStack_1a0 == 0xbf ||
        ((((sStack_1a0 == 1 && (cStack_18f == '\x01')) && (sStack_18a == 0)) &&
         (((cStack_167 == '\x04' && (sStack_162 == 0)) && (lStack_158 == 0)))))))) break;
    goto code_r0x00013000bb83;
  case 0x2e:
    puVar2 = (undefined4 *)*param_3;
    lVar13 = param_3[2];
    if ((*(char *)(lVar13 + 1) == '\x04') || (*(char *)(lVar13 + 1) == '\x03')) {
      if ((*(short *)(lVar13 + 6) == 0x1f) || (*(short *)(lVar13 + 6) == 0x1c)) {
code_r0x00013000c001:
        *puVar2 = 1;
        break;
      }
      puVar9 = (undefined8 *)func_0x00013001427d(*(undefined8 *)(param_3[1] + 0x10));
      if (puVar9 != (undefined8 *)0x0) {
        lVar8 = func_0x000130014229(*(undefined8 *)(param_1 + 0x78),*puVar9,0x41);
        uVar7 = (uint)lVar8;
        if (lVar8 == -1) {
          uVar7 = 0xffffffff;
        }
        if ((-1 < (int)uVar7) && (*(ushort *)(lVar13 + 6) == uVar7)) goto code_r0x00013000c001;
      }
    }
    *puVar2 = 0;
    break;
  case 0x34:
    pcVar14 = (char *)*param_3;
    if ((pcVar14 != (char *)0x0) && (cVar4 = *pcVar14, cVar4 != '\0')) {
      if (cVar4 == '$') {
        pcVar14 = pcVar14 + 1;
        cVar4 = *pcVar14;
      }
      if ((((((((cVar4 == 'r') || (*pcVar14 == 'R')) &&
              ((-1 < pcVar14[1] &&
               ((iVar6 = isdigit(pcVar14[1]), iVar6 != 0 &&
                (uVar7 = atoi(pcVar14 + 1), uVar7 < 0x20)))))) ||
             (iVar6 = _stricmp(pcVar14,&UNK_13001a5cc), iVar6 == 0)) ||
            ((((iVar6 = _stricmp(pcVar14,&UNK_13001a5c8), iVar6 == 0 ||
               (iVar6 = _stricmp(pcVar14,&UNK_13001a5c4), iVar6 == 0)) ||
              (iVar6 = _stricmp(pcVar14,&UNK_13001a5c0), iVar6 == 0)) ||
             (iVar6 = _stricmp(pcVar14,&UNK_13001ae50), iVar6 == 0)))) ||
           ((((*pcVar14 + 0xbaU & 0xdf) == 0 && ((pcVar14[1] + 0xadU & 0xdf) == 0)) &&
            ((-1 < pcVar14[2] &&
             ((iVar6 = isdigit(pcVar14[2]), iVar6 != 0 && (uVar7 = atoi(pcVar14 + 2), uVar7 < 0x40))
             )))))) ||
          (((*pcVar14 + 0xbaU & 0xdf) == 0 &&
           (((((pcVar14[1] + 0xbcU & 0xdf) == 0 && (-1 < pcVar14[2])) &&
             (iVar6 = isdigit(pcVar14[2]), iVar6 != 0)) && (uVar7 = atoi(pcVar14 + 2), uVar7 < 0x20)
            ))))) ||
         (((((*pcVar14 + 0xbcU & 0xdf) == 0 && (-1 < pcVar14[1])) &&
           ((iVar6 = isdigit(pcVar14[1]), iVar6 != 0 && (uVar7 = atoi(pcVar14 + 1), uVar7 < 0x20))))
          || (((iVar6 = _strnicmp(pcVar14,&UNK_13001ae54,3), iVar6 == 0 && (-1 < pcVar14[3])) &&
              ((iVar6 = isdigit(pcVar14[3]), iVar6 != 0 && (uVar7 = atoi(pcVar14 + 3), uVar7 < 0x20)
               ))))))) break;
    }
code_r0x00013000bb83:
    break;
  case 0x35:
    FUN_13000ac10(param_1,*param_3,param_3[1]);
    break;
  case 0x37:
    FUN_13000b690(param_1,*param_3,param_3[1],param_3[2]);
    break;
  case 0x3b:
    FUN_130011150(param_1,*param_3,0);
    break;
  case 0x3c:
    *(undefined4 *)*param_3 = 0;
    break;
  case 0x51:
    puVar9 = (undefined8 *)*param_3;
    uVar10 = func_0x000130005780(param_1,param_3[1]);
    *puVar9 = uVar10;
    break;
  case 0x53:
    plVar12 = (longlong *)*param_3;
    plStack_1f8 = (longlong *)0x0;
    uStack_1f0 = 0;
    uStack_1e8 = 0;
    cStack_1e0 = '\0';
    uStack_208 = 0;
    cVar4 = FUN_1300137f0(&plStack_1f8,(int)param_3[2],*(undefined8 *)(param_3[1] + 0x10),param_1);
    if (((cVar4 != '\0') && ((byte)(cStack_1e0 - 10U) < 2)) && (cStack_1e0 != '\0')) {
      if (uStack_1f0 == 1) {
code_r0x00013000c4d4:
        *plVar12 = *plStack_1f8;
      }
      else {
        plVar3 = plStack_1f8;
        do {
          plVar3 = plVar3 + 3;
          if (plVar3 == plStack_1f8 + uStack_1f0 * 3) goto code_r0x00013000c4d4;
        } while (*plVar3 == *plStack_1f8);
      }
    }
    if (plStack_1f8 != (longlong *)0x0) {
      uStack_1f0 = 0;
      func_0x000130014217(plStack_1f8);
    }
    break;
  case 0x56:
    func_0x0001300143bb(0xffffffffffffffff,0xffffffffffffffff,0);
    goto code_r0x00013000be7e;
  case 0x5e:
    FUN_130013bf0(*param_3);
    break;
  case 0x5f:
    func_0x000130014325(param_1 + 0x78,&UNK_13001ae40,0,1);
    break;
  case 0x62:
  }
code_r0x00013000c6da:
  FUN_130014520(uStack_48 ^ (ulonglong)auStack_228);
  return;
code_r0x00013000be7e:
  lVar8 = func_0x000130014229(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffe,0x41);
  lVar13 = lVar8 + -1;
  if (lVar8 == 0) {
    lVar13 = -1;
  }
  *(longlong *)(param_1 + 0x80) = lVar13;
  lVar8 = func_0x000130014229(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffd,0x41);
  lVar13 = lVar8 + -1;
  if (lVar8 == 0) {
    lVar13 = -1;
  }
  *(longlong *)(param_1 + 0xb0) = lVar13;
  lVar13 = func_0x000130014229(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,0x41);
  if (lVar13 == 0) {
    lVar13 = 0x1f;
  }
  *(short *)(param_1 + 0xa8) = (short)lVar13;
  goto code_r0x00013000c6da;
}

