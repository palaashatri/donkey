// requested: 0x13005d060
// resolved: FUN_13005d060 @ 13005d060


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_13005d060(longlong param_1,longlong param_2,ulonglong *param_3)

{
  ushort uVar1;
  short sVar2;
  int *piVar3;
  longlong *plVar4;
  undefined4 *puVar5;
  uint7 uVar6;
  undefined1 *puVar7;
  char cVar8;
  byte bVar9;
  uint uVar10;
  int iVar11;
  undefined4 uVar12;
  undefined8 uVar13;
  longlong lVar14;
  longlong lVar15;
  ulonglong *puVar16;
  ulonglong uVar17;
  ulonglong uVar18;
  longlong lVar19;
  char *pcVar20;
  undefined8 uVar21;
  ulonglong uVar22;
  uint uVar23;
  int *piVar24;
  ulonglong uVar25;
  undefined *puVar26;
  undefined8 *puVar27;
  longlong *plVar28;
  longlong lVar29;
  bool bVar30;
  undefined1 auStack_3d8 [32];
  ulonglong uStack_3b8;
  ulonglong uStack_3b0;
  ulonglong uStack_3a8;
  ulonglong uStack_3a0;
  undefined8 uStack_398;
  byte abStack_388 [8];
  ulonglong uStack_380;
  ulonglong uStack_378;
  longlong lStack_370;
  undefined8 uStack_368;
  undefined8 uStack_360;
  undefined8 uStack_358;
  longlong lStack_350;
  undefined8 uStack_348;
  undefined8 uStack_340;
  undefined4 uStack_338;
  longlong lStack_328;
  ulonglong uStack_320;
  longlong lStack_318;
  ulonglong uStack_310;
  undefined8 uStack_308;
  undefined2 uStack_300;
  undefined1 uStack_2fe;
  undefined1 uStack_2fd;
  undefined2 uStack_2fc;
  undefined8 uStack_2f8;
  undefined8 uStack_2f0;
  undefined8 uStack_2e8;
  undefined8 uStack_2e0;
  undefined8 uStack_2d8;
  undefined8 uStack_2d0;
  undefined8 uStack_2c8;
  undefined8 uStack_2c0;
  undefined8 uStack_2b8;
  undefined8 uStack_2b0;
  undefined8 uStack_2a8;
  undefined8 uStack_2a0;
  undefined8 uStack_298;
  undefined8 uStack_290;
  undefined8 uStack_288;
  undefined8 uStack_280;
  undefined8 uStack_278;
  undefined1 uStack_270;
  undefined4 uStack_26c;
  undefined1 auStack_1b8 [72];
  char acStack_170 [296];
  ulonglong uStack_48;
  
  uStack_48 = _DAT_13015c440 ^ (ulonglong)auStack_3d8;
  iVar11 = 0;
  lVar29 = -1;
  uVar6 = uStack_3b8._1_7_;
  if (1000 < param_2) {
    if (param_2 < 0x7d1) {
      if (param_2 != 2000) {
        switch(param_2) {
        case 0x3e9:
          plVar4 = (longlong *)*param_3;
          uVar25 = param_3[1];
          func_0x000130005eb0(&lStack_328);
          if ((uVar25 != 0xffffffffffffffff) &&
             (iVar11 = func_0x00013006138e(&lStack_328,uVar25), iVar11 != 0)) {
            switch((short)uStack_310) {
            case 0x10:
            case 0x11:
            case 0x12:
            case 0x2e:
            case 0x2f:
            case 0x30:
            case 0x6c:
            case 0x6d:
            case 0x6e:
            case 0x6f:
            case 0x70:
            case 0x71:
            case 0x72:
            case 0x73:
            case 0x74:
            case 0x75:
            case 0x76:
            case 0x77:
code_r0x00013005e56d:
              lVar29 = (uStack_310 >> 0x10 & 0xffff) + lStack_318;
              break;
            case 0x1c:
            case 0x2d:
            case 0x6b:
            case 0x7c:
            case 0x85:
            case 0xa7:
            case 0xcf:
              if ((uStack_310 & 0x600000000) != 0) goto code_r0x00013005e56d;
            }
          }
          *plVar4 = lVar29;
          break;
        case 0x3ea:
          uVar25 = *param_3;
          plVar4 = (longlong *)param_3[1];
          uVar1 = *(ushort *)(plVar4 + 3);
          uVar10 = (uint)uVar1;
          if (uVar1 < 0xa0) {
            if (uVar1 == 0x9f) goto code_r0x00013005dc1e;
            if (uVar10 == 0x10) {
              if ((char)param_3[2] != '\0') goto code_r0x00013005e683;
code_r0x00013005e629:
              if (*(char *)((longlong)plVar4 + 0x29) == '\a') {
                uVar17 = plVar4[7] + *plVar4 * 0x10;
                uVar18 = *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10);
                uVar22 = uVar17;
                if (uVar17 == uVar18) {
                  uVar22 = 0xffffffffffffffff;
                }
                uStack_380 = uVar18 & uVar17;
                if (uVar22 == 0xffffffffffffffff) {
                  uStack_380 = uVar17;
                }
                FUN_130060ad0(uVar25,&uStack_380);
                uVar10 = (uint)*(ushort *)(plVar4 + 3);
              }
              else if (*(char *)((longlong)plVar4 + 0x29) == '\x06') goto code_r0x00013005dc1e;
            }
            else {
              if ((uVar10 != 0x11) && (uVar10 != 0x12)) {
                if (uVar10 != 0x57) {
                  if (uVar10 == 0x58) break;
                  goto code_r0x00013005e629;
                }
                goto code_r0x00013005dc1e;
              }
              if ((char)param_3[2] == '\0') break;
            }
code_r0x00013005e683:
            lVar29 = *(longlong *)(param_1 + 0x10);
            if ((((int)uVar10 < *(int *)(lVar29 + 0x68)) || (*(int *)(lVar29 + 0x6c) <= (int)uVar10)
                ) || ((*(byte *)(*(longlong *)(lVar29 + 0x70) + 8 +
                                (longlong)(int)(uVar10 - *(int *)(lVar29 + 0x68)) * 0x10) & 1) == 0)
               ) {
              uStack_380 = (ulonglong)*(ushort *)((longlong)plVar4 + 0x1a) + plVar4[2];
              FUN_130060ad0(uVar25,&uStack_380);
            }
            break;
          }
          if (uVar1 < 0x2e1) {
            if (uVar1 != 0x2e0) {
              bVar30 = uVar10 == 0xa0;
              goto code_r0x00013005e623;
            }
          }
          else if ((((uVar10 != 0x2e1) && (uVar10 != 0x2e2)) && (uVar10 != 0x2e3)) &&
                  (uVar10 != 0x2e4)) {
            bVar30 = uVar10 == 0x2e5;
code_r0x00013005e623:
            if (!bVar30) goto code_r0x00013005e629;
          }
          goto code_r0x00013005dc1e;
        case 0x3eb:
          plVar4 = (longlong *)*param_3;
          lVar29 = func_0x000130061a06(param_3[1],0);
          if ((lVar29 == -1) || (cVar8 = func_0x000130061322(lVar29), cVar8 != -0x65)) {
            lVar29 = -1;
          }
          *plVar4 = lVar29;
          break;
        case 0x3ec:
          uVar25 = param_3[1];
          cVar8 = *(char *)(uVar25 + 0x29);
          if ((cVar8 == '\x02') || (((cVar8 - 3U & 0xf6) == 0 && (cVar8 != '\f')))) {
code_r0x00013005e76b:
            lVar29 = 0;
          }
          else if (cVar8 == '\x01') {
            uVar1 = *(ushort *)(uVar25 + 0x2e);
            if ((((ushort)(uVar1 - 0x38) < 0x18) || ((100 < uVar1 && (uVar1 < 0x75)))) ||
               ((ushort)(uVar1 - 0x2d) < 8)) goto code_r0x00013005e76b;
            uVar1 = *(ushort *)(uVar25 + 0x2e);
            if (((ushort)(uVar1 - 0x38) < 0x18) || ((100 < uVar1 && (uVar1 < 0x75)))) {
              *(undefined4 *)*param_3 = 1;
              break;
            }
          }
          *(undefined4 *)*param_3 = (int)lVar29;
          break;
        case 0x3ed:
          uVar25 = *param_3;
          uVar18 = param_3[1];
          uVar22 = param_3[2];
          sVar2 = *(short *)(uVar25 + 0x18);
          if ((((3 < (ushort)(sVar2 - 0x94U)) && (sVar2 != 0x15d)) && (sVar2 != 0x30)) &&
             ((ushort)(sVar2 - 0x8bU) < 4)) {
            uVar12 = (**(code **)callui_exref)(0x42b);
            uStack_398 = 0;
            uStack_3b0 = CONCAT44(uStack_3b0._4_4_,uVar12);
            uStack_3b8 = CONCAT44(uStack_3b8._4_4_,1);
            uStack_3a8 = uVar18;
            uStack_3a0 = uVar22;
            FUN_130060b70(param_1,uVar25,1,&uStack_380);
          }
          break;
        case 0x3ee:
          FUN_13005f3a0(param_1,*param_3,param_3[1],param_3[2]);
          break;
        case 0x3ef:
          uStack_3a8 = param_3[5];
          uStack_3b0 = param_3[4];
          uStack_3b8 = CONCAT44(uStack_3b8._4_4_,(int)param_3[3]);
          FUN_130053450(param_1,*param_3,param_3[1],(int)param_3[2]);
          break;
        case 0x3f0:
          puVar16 = (ulonglong *)*param_3;
          uVar25 = param_3[2];
          uVar10 = FUN_13005ffc0(uVar25,param_3[1]);
          if ((int)uVar10 < 0x10) {
code_r0x00013005e44a:
            if (uVar10 == 0xffffffff) goto code_r0x00013005dc1e;
          }
          else if ((int)uVar10 < 0x1c) {
            uVar10 = (uint)(byte)(&UNK_130150368)[(int)uVar10];
            goto code_r0x00013005e44a;
          }
          cVar8 = func_0x0001300612c2(3,4);
          if (cVar8 == '\0') {
            if (uVar10 == 0x1c) {
              *puVar16 = (ulonglong)&UNK_130150384;
              break;
            }
            if ((int)uVar10 < 8) {
              *puVar16 = *(ulonglong *)(&UNK_13014f090 + (longlong)(int)uVar10 * 8);
              break;
            }
code_r0x00013005e507:
            puVar26 = *(undefined **)(&UNK_13014e6d0 + (longlong)(int)uVar10 * 8);
          }
          else {
            puVar26 = &UNK_130140e3c;
            iVar11 = _stricmp(uVar25,&UNK_130140e3c);
            if ((iVar11 == 0) ||
               ((uVar10 < 8 &&
                (iVar11 = _stricmp(uVar25,*(undefined8 *)
                                           (&UNK_13014f0f0 + (longlong)(int)uVar10 * 8)),
                iVar11 == 0)))) {
              *puVar16 = uVar25;
              break;
            }
            if (uVar10 != 0x1c) {
              if (uVar10 < 8) {
                *puVar16 = *(ulonglong *)(&UNK_13014f0f0 + (longlong)(int)uVar10 * 8);
                break;
              }
              goto code_r0x00013005e507;
            }
          }
          *puVar16 = (ulonglong)puVar26;
          break;
        case 0x3f1:
          uVar25 = *param_3;
          uVar17 = param_3[1];
          uVar18 = param_3[2];
          uVar22 = param_3[3];
          uStack_358 = (undefined8 *)0x800000028;
          lStack_350 = 0;
          uStack_348 = 0;
          uStack_340 = 0;
          uStack_338 = 0xffffffff;
          iVar11 = FUN_13005c750(*(undefined8 *)dbg_exref,6,&uStack_358);
          if ((iVar11 != 0) && (uStack_358._4_4_ == 8)) {
            uStack_3b8 = uVar22;
            FUN_130053de0(param_1,uVar25,(int)uVar17,uVar18);
          }
          if (lStack_350 != 0) {
            uStack_348 = 0;
            func_0x00013006127a();
          }
          break;
        default:
          goto code_r0x00013005e0f0;
        }
        goto code_r0x00013005e0f3;
      }
      FUN_13003d410();
      goto code_r0x00013005e0f0;
    }
    if (param_2 < 0xbb9) {
      if (param_2 == 3000) {
        uVar10 = *(uint *)(param_1 + 0x264) | 0x100;
        if ((int)*param_3 == 0) {
          uVar10 = *(uint *)(param_1 + 0x264) & 0xfffffeff;
        }
        *(uint *)(param_1 + 0x264) = uVar10;
        goto code_r0x00013005e0f0;
      }
      switch(param_2) {
      case 0x7d1:
        uVar25 = *param_3;
        uVar18 = param_3[1];
        if ((char)param_3[2] == '\x01') {
          uStack_358 = (undefined8 *)0x0;
          lStack_350 = 0;
          uStack_348 = 0;
          uStack_358 = (undefined8 *)func_0x0001300612b0(&uStack_358,0,1,1);
          lStack_350 = 1;
          *(undefined1 *)uStack_358 = 0;
          FUN_1300609b0(uVar25,&uStack_358);
          if (uStack_358 != (undefined8 *)0x0) {
            lStack_350 = 0;
            func_0x00013006127a();
          }
          uStack_358 = (undefined8 *)0x0;
          lStack_350 = 0;
          uStack_348 = 0;
          uStack_358 = (undefined8 *)func_0x0001300612b0(&uStack_358,0,6,1);
          lStack_350 = 6;
          func_0x000130062d70(uStack_358,&UNK_13006a400,5);
          *(undefined1 *)((longlong)uStack_358 + 5) = 0;
          FUN_1300609b0(uVar25,&uStack_358);
        }
        else {
          bVar9 = func_0x0001300612bc(0x39);
          if ((bVar9 & 0xf) != 6) break;
          cVar8 = func_0x0001300612c2(3,4);
          uStack_348 = 0;
          uStack_358 = (undefined8 *)0x0;
          lStack_350 = 0;
          if (cVar8 == '\0') {
            uStack_358 = (undefined8 *)func_0x0001300612b0(&uStack_358,0,9,1);
            lStack_350 = 9;
            *uStack_358 = 0x346e67696c61382d;
            *(undefined1 *)(uStack_358 + 1) = 0;
            FUN_1300609b0(uVar25,&uStack_358);
            if (uStack_358 != (undefined8 *)0x0) {
              lStack_350 = 0;
              func_0x00013006127a();
            }
            uStack_358 = (undefined8 *)0x0;
            lStack_350 = 0;
            uStack_348 = 0;
            uStack_358 = (undefined8 *)func_0x0001300612b0(&uStack_358,0,0x58,1);
            lStack_350 = 0x58;
            func_0x000130062d70(uStack_358,&UNK_130151bf0,0x57);
            *(undefined1 *)((longlong)uStack_358 + 0x57) = 0;
            FUN_1300609b0(uVar18,&uStack_358);
          }
          else {
            uStack_358 = (undefined8 *)func_0x0001300612b0(&uStack_358,0,1,1);
            lStack_350 = 1;
            *(undefined1 *)uStack_358 = 0;
            FUN_1300609b0(uVar25,&uStack_358);
          }
        }
        if (uStack_358 != (undefined8 *)0x0) {
          lStack_350 = 0;
          func_0x00013006127a();
        }
        break;
      case 0x7d2:
        break;
      default:
        goto code_r0x00013005e0f0;
      case 0x7d4:
        piVar3 = (int *)*param_3;
        uVar10 = (uint)param_3[1];
        if (uVar10 < 0x11) {
          uVar10 = func_0x0001300612bc(99);
        }
        if ((uVar10 == 0xb0) || (uVar10 == 0x100)) {
          if (uVar10 < 0x11) {
            uVar10 = func_0x0001300612bc(99);
          }
          if (uVar10 == 0xb0) {
            uVar25 = func_0x0001300612bc(0x58);
            if (0x397 < uVar25) {
code_r0x00013005ec93:
              FUN_130039b50(piVar3);
              break;
            }
            cVar8 = func_0x0001300612c2(3,4);
            if (cVar8 != '\0') {
              func_0x0001300613dc(&uStack_380,&UNK_13006a3d0,0,0);
              uVar10 = func_0x0001300613e8(uStack_380,0,0x41);
              if (0x74 < uVar10) {
                lVar29 = func_0x0001300615bc();
                if ((*(int *)(lVar29 + 4) == 0) ||
                   (((uVar23 = *(int *)(lVar29 + 4) - 0xd, uVar23 < 0x3c &&
                     ((0x800000000000005U >> ((ulonglong)uVar23 & 0x3f) & 1) != 0)) &&
                    (0x75 < uVar10)))) goto code_r0x00013005ec93;
              }
            }
          }
          *piVar3 = 0;
          if (*(longlong *)(piVar3 + 2) != 0) {
            piVar3[4] = 0;
            piVar3[5] = 0;
            func_0x00013006127a();
            piVar3[2] = 0;
            piVar3[3] = 0;
            piVar3[6] = 0;
            piVar3[7] = 0;
          }
          if (*(longlong *)(piVar3 + 8) != 0) {
            piVar3[10] = 0;
            piVar3[0xb] = 0;
            func_0x00013006127a();
            piVar3[8] = 0;
            piVar3[9] = 0;
            piVar3[0xc] = 0;
            piVar3[0xd] = 0;
          }
          piVar3[1] = piVar3[4];
          if ((*piVar3 == 2) || ((*piVar3 - 4U & 0xfffffffd) == 0)) {
            piVar3[1] = piVar3[4] + piVar3[10];
          }
          break;
        }
        if (uVar10 == 0x40) {
          FUN_13003a900(piVar3);
          break;
        }
        if (uVar10 == 0x70) {
          FUN_1300398e0(piVar3);
          break;
        }
        if (uVar10 == 0x80) {
          FUN_13003a790(piVar3);
          break;
        }
        goto code_r0x00013005e0f0;
      case 0x7d5:
        uStack_3a8 = param_3[5];
        uStack_3b0 = param_3[4];
        uStack_3b8 = CONCAT71(uVar6,(char)param_3[3]);
        FUN_130039d50(param_1,*param_3,param_3[1],param_3[2]);
        break;
      case 0x7d6:
        FUN_130045c70(param_1,*param_3);
        break;
      case 0x7d7:
        puVar5 = (undefined4 *)*param_3;
        uVar12 = FUN_1300246e0(param_3[1]);
        *puVar5 = uVar12;
        break;
      case 0x7d8:
        FUN_13003bc60(*param_3,param_3[1],(int)param_3[2]);
        break;
      case 0x7d9:
        uVar25 = *param_3;
        cVar8 = FUN_13005c450(uVar25);
        if (cVar8 == '\0') {
          FUN_13003b520(uVar25);
        }
        break;
      case 0x7da:
        FUN_13003c190(*param_3,param_3[1],(int)param_3[3]);
        break;
      case 0x7dc:
        uVar25 = *param_3;
        uVar18 = param_3[1];
        cVar8 = FUN_13005c450(uVar18);
        if (cVar8 == '\0') {
          FUN_13003c230(uVar25,uVar18);
        }
        break;
      case 0x7dd:
        FUN_13005f580(*param_3,param_3[1]);
        break;
      case 0x7de:
        FUN_13003c780(param_1,*param_3,param_3[1]);
        break;
      case 0x7df:
        puVar5 = (undefined4 *)*param_3;
        uVar12 = FUN_13003c470(param_1,param_3[1],param_3[2]);
        *puVar5 = uVar12;
        break;
      case 0x7e0:
        FUN_13003dbe0(param_1,*param_3,param_3[1],param_3[2]);
        break;
      case 0x7e4:
        uVar25 = *param_3;
        uVar18 = param_3[1];
        cVar8 = func_0x0001300612c2(3,4);
        if (cVar8 == '\0') {
code_r0x00013005edf7:
          *(undefined8 *)(uVar25 + 0x10) = 0;
        }
        else {
          if ((int)uVar18 != 0x50) {
            bVar9 = func_0x0001300612bc(0x39);
            if (((bVar9 & 0xf) != 1) &&
               (((bVar9 & 0xf) != 0 || (iVar11 = func_0x0001300612bc(5), iVar11 != 0xb))))
            goto code_r0x00013005edf7;
          }
          *(undefined8 *)(uVar25 + 0x10) = 0x20;
        }
      }
      goto code_r0x00013005e0f3;
    }
    switch(param_2) {
    case 0xbb9:
      cVar8 = FUN_1300113a0(*param_3,param_1,param_3[1]);
      goto code_r0x00013005e0e8;
    case 0xbba:
      FUN_130011c70(param_3[1],param_1,*param_3);
      break;
    default:
      goto code_r0x00013005e0f0;
    case 0xbbc:
      puVar5 = (undefined4 *)*param_3;
      uVar12 = FUN_130014970(param_3[1],param_1,*(undefined8 *)(param_3[2] + 0x10),0);
      *puVar5 = uVar12;
      break;
    case 0xbbd:
      goto code_r0x00013005ee9a;
    case 0xbbe:
      func_0x000130061640(*param_3,param_1 + 0xd1,param_3[1]);
      goto code_r0x00013005e0f0;
    case 0xbbf:
      piVar3 = (int *)*param_3;
      iVar11 = FUN_13004e190(param_1,param_3[2],param_3[1]);
      if ((iVar11 != -1) && (piVar3 != (int *)0x0)) {
        *piVar3 = iVar11;
      }
      break;
    case 0xbc0:
      FUN_13003ec30();
      break;
    case 0xbc1:
      func_0x000130035e50(param_1,*param_3);
      break;
    case 0xbc2:
      func_0x0001300356e0();
      break;
    case 0xbc3:
      FUN_130034d50(param_1,*param_3,(char)param_3[1],(char)param_3[2]);
      break;
    case 0xbc4:
      puVar27 = (undefined8 *)*param_3;
      uVar21 = FUN_1300574b0(param_3[1],param_3[2]);
      *puVar27 = uVar21;
      break;
    case 0xbc5:
      *(undefined4 *)*param_3 = *(undefined4 *)(param_1 + 0x264);
      break;
    case 0xbc6:
      FUN_13000bec0(param_1,*param_3,param_3[1]);
      break;
    case 0xbc7:
      uStack_380 = param_3[1] - *param_3;
      uStack_3b8 = CONCAT44(uStack_3b8._4_4_,0x172);
      func_0x0001300612da(*(undefined8 *)(param_1 + 0x1d8),*param_3,&uStack_380,8);
      break;
    case 0xbc8:
      func_0x0001300612e0(*(undefined8 *)(param_1 + 0x1d8),*param_3,0x172);
    }
    goto code_r0x00013005e0f3;
  }
  if (param_2 == 1000) {
    puVar27 = (undefined8 *)*param_3;
    uStack_3b8 = param_3[4];
    uVar21 = FUN_130060390(param_1,param_3[1],(int)param_3[2],param_3[3]);
    *puVar27 = uVar21;
    goto code_r0x00013005e0f3;
  }
  switch(param_2) {
  case 0:
    *(undefined1 *)(param_1 + 0x90) = 0;
    func_0x000130061a42(3,param_1 + 0x78,&LPH,0);
    func_0x0001300613dc(param_1 + 0x1d8,&UNK_130067e58,0,1);
    func_0x0001300613dc(param_1 + 600,&UNK_130151e60,0,1);
    func_0x000130060cc0(param_1,param_1 + 0x1e0);
    func_0x0001300362a0(param_1);
    FUN_1300045d0(param_1);
    puVar27 = (undefined8 *)&UNK_130150170;
    plVar4 = (longlong *)(param_1 + 0x98);
    do {
      iVar11 = func_0x000130061a0c(*puVar27);
      uVar25 = *(longlong *)(param_1 + 0xa0) + 1;
      if (*(ulonglong *)(param_1 + 0xa8) < uVar25) {
        lVar29 = func_0x0001300612b0(plVar4,*plVar4,uVar25,4);
        *plVar4 = lVar29;
      }
      *(int *)(*plVar4 + *(longlong *)(param_1 + 0xa0) * 4) = iVar11;
      *(longlong *)(param_1 + 0xa0) = *(longlong *)(param_1 + 0xa0) + 1;
      if (iVar11 != -1) {
        func_0x000130061a18(0,iVar11);
      }
      puVar27 = puVar27 + 1;
    } while (puVar27 != (undefined8 *)&UNK_1301501f8);
    cVar8 = func_0x0001300612b6();
    if (cVar8 != '\0') {
      func_0x0001300613dc(&uStack_380,&UNK_130067e98,0,0);
      *(ulonglong *)(param_1 + 0x658) = uStack_380;
      func_0x0001300613dc(&uStack_380,&UNK_1300679e8,0,0);
      *(ulonglong *)(param_1 + 0x640) = uStack_380;
      func_0x0001300613dc(&uStack_380,&UNK_130067118,0,0);
      *(ulonglong *)(param_1 + 0x6f0) = uStack_380;
    }
    goto code_r0x00013005e0f0;
  case 1:
    piVar24 = *(int **)(param_1 + 0x98);
    piVar3 = piVar24 + *(longlong *)(param_1 + 0xa0);
    for (; piVar24 != piVar3; piVar24 = piVar24 + 1) {
      if (*piVar24 != -1) {
        func_0x000130061a12();
      }
    }
    if (*(longlong *)(param_1 + 0x98) != 0) {
      *(undefined8 *)(param_1 + 0xa0) = 0;
      func_0x00013006127a();
      *(undefined8 *)(param_1 + 0x98) = 0;
      *(undefined8 *)(param_1 + 0xa8) = 0;
    }
    FUN_130004610(param_1);
    func_0x000130061a48(3,param_1 + 0x78);
    func_0x000130061a60(uRam000000013015c5b8);
    goto code_r0x00013005e0f0;
  case 2:
    uVar25 = *param_3;
    *(int *)(param_1 + 0x250) = (int)uVar25;
    uVar10 = *(uint *)(&UNK_13014f150 + (longlong)(int)uVar25 * 4);
    *(uint *)(param_1 + 0x254) = uVar10;
    uVar12 = 0x20;
    if ((uVar10 & 0x7d78f) != 0) {
      uVar12 = 0x22;
    }
    *(undefined4 *)(*(longlong *)(param_1 + 0x10) + 0x48) = uVar12;
  default:
    goto code_r0x00013005e0f0;
  case 4:
    uVar25 = *param_3;
    *(undefined1 *)(param_1 + 0x90) = 1;
    iVar11 = func_0x0001300612bc(5);
    if (iVar11 == 0xb) {
      func_0x0001300617ba(0,0x21,0xffffffffffffffff);
      func_0x0001300617ba(0,0x22,0xffffffffffffffff);
    }
    FUN_130030190(param_1);
    FUN_13005bbc0(uVar25,*(undefined8 *)(param_1 + 0x10),1);
    abStack_388[0] = 2;
    uStack_3b8 = CONCAT44(uStack_3b8._4_4_,0x70);
    func_0x0001300612da(*(undefined8 *)(param_1 + 0x1d8),0xffffffffffffffff,abStack_388,1);
    goto code_r0x00013005e0f0;
  case 5:
    *(undefined1 *)(param_1 + 0x90) = 1;
    uVar12 = func_0x0001300613e8(*(undefined8 *)(param_1 + 600),0,0x41);
    *(undefined4 *)(param_1 + 0x264) = uVar12;
    uVar12 = func_0x0001300613e8(*(undefined8 *)(param_1 + 600),1,0x41);
    *(undefined4 *)(param_1 + 0x268) = uVar12;
    FUN_130030190(param_1);
    lVar29 = func_0x0001300614f6(*(undefined8 *)(param_1 + 0x1d8),0x70);
    if (lVar29 == -1) {
      cVar8 = func_0x0001300612ce(*(undefined8 *)(param_1 + 0x1d8),0xffffffffffffffff,0x70);
      if (cVar8 == '\0') {
        *(undefined1 *)(param_1 + 0xd0) = 1;
        FUN_13002fe50(&UNK_130150648);
        (**(code **)callui_exref)(0x19);
        uVar25 = func_0x000130061712();
        iVar11 = 0;
        if (uVar25 != 0) {
          do {
            cVar8 = (**(code **)callui_exref)(0x1b);
            if (cVar8 != '\0') break;
            uVar21 = func_0x000130061a6c((longlong)iVar11);
            uVar13 = func_0x000130061718((longlong)iVar11);
            cVar8 = FUN_13005be70(param_1,uVar21,uVar13);
            if (cVar8 != '\0') {
              func_0x0001300615c2(uVar21,0);
            }
            iVar11 = iVar11 + 1;
          } while ((ulonglong)(longlong)iVar11 < uVar25);
        }
        abStack_388[0] = 1;
        uStack_3b8 = CONCAT44(uStack_3b8._4_4_,0x70);
        func_0x0001300612da(*(undefined8 *)(param_1 + 0x1d8),0xffffffffffffffff,abStack_388,1);
        (**(code **)callui_exref)(0x18,10,0);
      }
      else {
        if (cVar8 != '\x01') {
          if (cVar8 == '\x02') goto code_r0x00013005d451;
          FUN_1300218e0(&UNK_130150608);
        }
        *(undefined1 *)(param_1 + 0xd0) = 1;
      }
    }
code_r0x00013005d451:
    func_0x0001300613dc(&uStack_380,&UNK_130151e70,0,0);
    cVar8 = func_0x0001300619dc(&uStack_380);
    if (cVar8 != '\0') {
      uVar10 = *(uint *)(param_1 + 0x268) | 1;
      uStack_378 = (ulonglong)uVar10;
      *(uint *)(param_1 + 0x268) = uVar10;
      uStack_3b8 = CONCAT44(uStack_3b8._4_4_,0x41);
      func_0x0001300612da(*(undefined8 *)(param_1 + 600),1,&uStack_378,8);
    }
    func_0x00013006164c(&uStack_380);
    FUN_130050d20(param_1 + 0xb0);
    goto code_r0x00013005e0f0;
  case 8:
    plVar4 = (longlong *)param_3[3];
    uStack_3b8 = CONCAT71(uVar6,(char)param_3[4]);
    lVar29 = FUN_130060e50(param_1,*param_3,(int)param_3[1],param_3[2]);
    if ((lVar29 != 0) && (plVar4 != (longlong *)0x0)) {
      *plVar4 = lVar29;
    }
    break;
  case 10:
    func_0x000130044db0(param_1,*param_3);
    break;
  case 0xb:
    FUN_130051a00(param_1,*param_3);
    break;
  case 0xc:
    FUN_130057d10(param_1,*param_3);
    break;
  case 0xd:
    FUN_130057c50(param_1,*param_3);
    break;
  case 0xe:
    FUN_130058100(param_1,*param_3,param_3[1]);
    break;
  case 0xf:
    FUN_130057ff0(*param_3,param_3[1]);
    break;
  case 0x10:
    FUN_1300579d0(param_1,*param_3);
    break;
  case 0x11:
    func_0x000130058b30(*param_3);
    break;
  case 0x12:
    func_0x000130059100(*param_3);
    break;
  case 0x13:
    func_0x000130059d30(*param_3,param_3[1]);
    break;
  case 0x16:
    plVar4 = (longlong *)*param_3;
    uVar25 = param_3[1];
    cVar8 = func_0x000130061a78();
    if ((cVar8 == '\0') || ((*(uint *)(plVar4 + 0x5a) & 0x600) != 0x400)) {
      (**(code **)(*plVar4 + 0x158))(plVar4,(char)uVar25);
    }
    else {
      *(uint *)(plVar4 + 0x12) = *(uint *)(plVar4 + 0x12) | 0x800;
      (**(code **)(*plVar4 + 0x150))(plVar4,0);
    }
    break;
  case 0x1b:
    FUN_130034cf0(param_1,param_3);
    break;
  case 0x1c:
    uVar25 = *param_3;
    func_0x0001300612e0(*(undefined8 *)(param_1 + 0x1d8),uVar25,0x172);
    func_0x0001300612e0(*(undefined8 *)(param_1 + 0x1d8),uVar25,0x150);
    goto code_r0x00013005e0f0;
  case 0x1d:
    uVar25 = *param_3;
    if (((param_3[1] == 0) && (uVar10 = func_0x00013006131c(uVar25,4), (uVar10 & 0x600) == 0x400))
       && ((uVar10 & 0xc000) != 0x4000)) {
      cVar8 = func_0x000130061562(&uStack_380,uVar25,0);
      if ((cVar8 != '\0') && (cVar8 = func_0x000130061496(uStack_380), cVar8 != '\0')) {
        uVar21 = func_0x0001300613ee(uStack_380);
        uStack_3b8 = CONCAT44(uStack_3b8._4_4_,0x41);
        lVar29 = func_0x0001300612d4(uVar21,1,&uStack_378,8);
        if ((0 < lVar29) && (uStack_378 != 0)) goto code_r0x00013005e0f0;
      }
      cVar8 = func_0x00013006141e(&uStack_358,uVar25,2);
      if (cVar8 != '\0') {
        while( true ) {
          uVar10 = func_0x00013006131c(uStack_358,4);
          puVar7 = (undefined1 *)uStack_358;
          if ((uVar10 & 0x600) != 0x600) break;
          func_0x000130005eb0(auStack_1b8);
          func_0x00013006138e(auStack_1b8,puVar7);
          lVar29 = 0;
          pcVar20 = acStack_170;
          while ((pcVar20[-0x1f] != '\x04' && ((pcVar20[-0x1f] != '\x02' || (*pcVar20 == '\0'))))) {
            lVar29 = lVar29 + 1;
            pcVar20 = pcVar20 + 0x28;
            if (7 < lVar29) goto joined_r0x00013005d69d;
          }
          cVar8 = func_0x000130061424(&uStack_358);
          if (cVar8 == '\0') break;
        }
      }
      goto joined_r0x00013005d69d;
    }
    goto code_r0x00013005e0f0;
  case 0x1e:
    uVar25 = *param_3;
    uVar18 = param_3[1];
    FUN_13005be70(param_1,uVar25,uVar18);
    FUN_130034e50(param_1,uVar25,uVar18);
    break;
  case 0x1f:
    if (((int)*param_3 == 0x57) || ((int)*param_3 == 0x11)) {
code_r0x00013005dc1b:
    }
    goto code_r0x00013005dc1e;
  case 0x20:
    FUN_130019680(param_1,*param_3,(int)param_3[1]);
    break;
  case 0x21:
    uVar1 = *(ushort *)(*param_3 + 0x18);
    if ((((0x34 < uVar1) && (uVar1 < 0x56)) || ((ushort)(uVar1 - 0xe5) < 0x18)) || (uVar1 == 0x2f))
    goto code_r0x00013005dc1b;
    if ((ushort)(uVar1 - 0x6c) < 0xc) break;
code_r0x00013005dc1e:
    break;
  case 0x22:
    uVar25 = *param_3;
    cVar8 = func_0x00013006143c(*(undefined2 *)(uVar25 + 0x18),2);
    if (cVar8 != '\0') {
      func_0x00013003ebe0(uVar25);
    }
    break;
  case 0x23:
    uVar25 = *param_3;
    uVar1 = *(ushort *)(uVar25 + 0x18);
    if (0x24d < uVar1) {
      switch(uVar1) {
      case 0x2e0:
      case 0x2e1:
      case 0x2e2:
      case 0x2e3:
      case 0x2e4:
      case 0x2e5:
        goto code_r0x00013005dcde;
      default:
code_r0x00013005dd1e:
        if ((uVar1 != 0x5e) && ((param_3[1] & 1) == 0)) {
          if ((uVar1 == 0x56) ||
             ((uVar1 == 0x10 &&
              (uVar18 = func_0x00013006131c(*(undefined8 *)(uVar25 + 0x10),4),
              (uVar18 >> 0x10 & 1) != 0)))) {
            if (*(short *)(uVar25 + 0x18) == 0x10) {
              lVar29 = *(longlong *)(uVar25 + 0x10);
            }
            else {
              lVar29 = FUN_130057290(param_1,uVar25,uVar25 + 0x28);
            }
          }
          else {
            lVar29 = func_0x000130061382(*(undefined8 *)(uVar25 + 0x10));
            if (lVar29 == -1) goto code_r0x00013005e0f3;
          }
          uStack_3b8 = uStack_3b8 & 0xffffffffffffff00;
          FUN_13004c910(param_1,0,lVar29,0);
        }
        goto code_r0x00013005e0f3;
      }
    }
    if (uVar1 != 0x24d) {
      switch(uVar1) {
      case 0x31:
      case 0x32:
      case 0x33:
      case 0x34:
      case 0x9f:
      case 0xa0:
        break;
      default:
        goto code_r0x00013005dd1e;
      }
    }
code_r0x00013005dcde:
    if ((param_3[1] & 2) != 0) {
      uStack_3b8 = CONCAT44(uStack_3b8._4_4_,0x172);
      func_0x0001300612d4(*(undefined8 *)(param_1 + 0x1d8),*(undefined8 *)(uVar25 + 0x10),0,8);
    }
    break;
  case 0x24:
    FUN_13001a280(param_1,*param_3,(int)param_3[1] != 0);
    break;
  case 0x25:
    if ((*(short *)(*param_3 + 0x18) == 0x58) || (*(short *)(*param_3 + 0x18) == 0x57)) break;
    cVar8 = func_0x00013003ebe0();
code_r0x00013005e0e8:
    if (cVar8 != '\0') break;
    goto code_r0x00013005e0f0;
  case 0x26:
    if ((*(short *)(*param_3 + 0x18) != 0x58) && (*(short *)(*param_3 + 0x18) != 0x57)) {
      func_0x00013003ebe0();
    }
    break;
  case 0x2b:
    FUN_130053550(*param_3);
    break;
  case 0x2c:
    uVar25 = *param_3;
    uStack_358 = (undefined8 *)0x0;
    lStack_350 = 0;
    uStack_348 = 0;
    lVar29 = func_0x0001300613a6(&uStack_358,uVar25,0x200,0);
    if (lVar29 < 1) {
      if (uStack_358 != (undefined8 *)0x0) {
        lStack_350 = 0;
        func_0x00013006127a();
      }
    }
    else {
      FUN_13004c5a0(uVar25,uStack_358);
      if (uStack_358 != (undefined8 *)0x0) {
        lStack_350 = 0;
        func_0x00013006127a();
      }
    }
    break;
  case 0x2e:
    puVar5 = (undefined4 *)*param_3;
    uVar12 = func_0x00013005a700(param_3[1],param_3[2]);
    *puVar5 = uVar12;
    break;
  case 0x2f:
    switch(*(undefined1 *)(*param_3 + 1)) {
    case 0:
    case 1:
    case 8:
    case 9:
    case 10:
    case 0xb:
    case 0xc:
    case 0xd:
      goto code_r0x00013005dc1e;
    default:
      goto code_r0x00013005dc1b;
    }
  case 0x30:
    func_0x0001300296d0(*param_3,param_3[1]);
    break;
  case 0x33:
    plVar4 = (longlong *)*param_3;
    uStack_380 = CONCAT44(uStack_380._4_4_,(int)param_3[1]);
    uVar25 = param_3[2];
    uStack_378 = CONCAT44(uStack_378._4_4_,(int)param_3[3]);
    bVar9 = func_0x0001300612c2(3,4);
    lStack_370 = 0;
    uStack_368 = 0;
    uStack_360 = 0;
    plVar28 = &lStack_370;
    if (plVar4 != (longlong *)0x0) {
      plVar28 = plVar4;
    }
    abStack_388[0] = bVar9;
    if ((int)uStack_378 != -1) {
      uVar18 = 2;
      if ((uVar25 - 6 & 0xfffffffffffffffb) != 0) {
        uVar18 = uVar25 >> 1;
      }
      cVar8 = FUN_13005f720(plVar28,uStack_378 & 0xffffffff,uVar18,bVar9);
      if (cVar8 == '\0') {
        if (lStack_370 != 0) {
          uStack_368 = 0;
          func_0x00013006127a();
        }
        break;
      }
      if (plVar28 != (longlong *)0x0) {
        lVar29 = plVar28[1] + -1;
        if (plVar28[1] == 0) {
          lVar29 = 0;
        }
        if ((ulonglong)plVar28[2] < lVar29 + 2U) {
          lVar19 = func_0x0001300612b0(plVar28,*plVar28,lVar29 + 2U,1);
          *plVar28 = lVar19;
        }
        plVar28[1] = lVar29 + 2;
        *(undefined1 *)(*plVar28 + lVar29) = 0x3a;
        *(undefined1 *)(*plVar28 + 1 + lVar29) = 0;
        bVar9 = abStack_388[0];
      }
      uVar25 = uVar25 - uVar18;
    }
    cVar8 = FUN_13005f720(plVar28,uStack_380 & 0xffffffff,uVar25,bVar9);
    if (cVar8 == '\0') {
      if (lStack_370 != 0) {
        uStack_368 = 0;
        func_0x00013006127a();
      }
    }
    else if (lStack_370 != 0) {
      uStack_368 = 0;
      func_0x00013006127a();
    }
    break;
  case 0x34:
    FUN_13005ffc0(*param_3,0);
    break;
  case 0x37:
    FUN_13004e400(param_1,*param_3,param_3[1],param_3[2]);
    break;
  case 0x38:
    if (*(int *)*param_3 == 1) {
      plVar4 = (longlong *)param_3[1];
      lVar29 = *plVar4;
      iVar11 = FUN_130048970(lVar29,&uStack_380,0,0);
      if (iVar11 == 0) {
        func_0x000130005eb0(&lStack_328);
        iVar11 = func_0x00013006138e(&lStack_328,lVar29);
        if (iVar11 != 0) {
          if ((((short)uStack_310 == 0x56) && (cVar8 = func_0x000130061322(lVar29), cVar8 != -0x15))
             && (lVar29 = func_0x000130061316(lVar29,plVar4[1],&UNK_13000bd90,0), lVar29 != -1)) {
            lVar14 = FUN_130057290(param_1,&lStack_328,&uStack_300);
            uVar25 = uStack_310 >> 0x10;
            lVar19 = *plVar4;
            lVar15 = FUN_130018b10(param_1,lVar14,plVar4[1]);
            if (lVar15 != lVar29) {
              plVar4[1] = (uVar25 & 0xffff) + lVar19;
              func_0x0001300613ac(lVar14,lVar14 + 1,0x14);
              func_0x0001300613ac(lVar14,lVar14 + 1,0x1e);
              goto code_r0x00013005e0f0;
            }
          }
          FUN_130017e80(param_1,plVar4);
        }
      }
      else {
        plVar4[1] = uStack_380;
        plVar4[2] = plVar4[2] & 0xfffffffffffffdff;
      }
    }
    goto code_r0x00013005e0f0;
  case 0x39:
    FUN_130027b60(param_1,*param_3);
    break;
  case 0x3b:
    func_0x0001300519f0(param_1,*param_3);
    break;
  case 0x3c:
    piVar3 = (int *)*param_3;
    uVar25 = param_3[1];
    if (uVar25 != 0) {
      cVar8 = func_0x000130061370(uVar25);
      iVar11 = 1 << (cVar8 + 4U & 0x1f);
      iVar11 = (int)((iVar11 >> 0x1f & 7U) + iVar11) >> 3;
      if ((*(byte *)(uVar25 + 0x10) & 2) != 0) {
        iVar11 = iVar11 * 2;
      }
    }
    *piVar3 = iVar11;
    break;
  case 0x43:
    uVar25 = *param_3;
    uVar18 = param_3[1];
    if ((*(uint *)(param_1 + 0x264) & 0x2000) == 0) {
      cVar8 = FUN_13004f450(param_1,uVar25,uVar18);
      if (cVar8 != '\0') break;
      cVar8 = FUN_13004ed20(param_1,uVar18);
      if (cVar8 != '\0') {
        FUN_130054b90(param_1,uVar25,uVar18,0xffffffffffffffff);
        uVar10 = func_0x00013006131c(uVar18,4);
        if (((uVar10 & 0x600) != 0x600) && (lVar29 = func_0x000130061352(uVar18), lVar29 == 0)) {
          func_0x00013006132e(uVar18,1,1,0);
          func_0x0001300613ac(uVar18,uVar18 + 1,0x14);
        }
        break;
      }
    }
    cVar8 = func_0x0001300612c2(3,4);
    if (((cVar8 != '\0') &&
        (puVar16 = (ulonglong *)func_0x000130061412(uVar18), puVar16 != (ulonglong *)0x0)) &&
       (*puVar16 == uVar18)) break;
    goto code_r0x00013005e0f0;
  case 0x46:
    if ((int)*param_3 == 0x28) {
      FUN_13000c150(param_1);
    }
    goto code_r0x00013005e0f0;
  case 0x47:
    cVar8 = FUN_13001b0f0(param_1,*param_3);
joined_r0x00013005d69d:
    if (cVar8 == '\0') break;
    goto code_r0x00013005e0f0;
  case 0x49:
    uVar25 = *param_3;
    *(ulonglong *)(param_1 + 200) = param_3[1];
    uVar18 = param_3[3];
    abStack_388[0] = (byte)param_3[4];
    uVar22 = param_3[5];
    uVar17 = func_0x00013006152c(param_3[2]);
    if (uVar22 == 0) {
      iVar11 = -2;
    }
    else {
      uStack_398 = 0;
      uStack_3a0 = 0;
      uStack_3a8 = CONCAT44(uStack_3a8._4_4_,(uint)abStack_388[0]);
      uStack_3b0 = CONCAT62(uStack_3b0._2_6_,
                            *(undefined2 *)
                             (&UNK_13014f198 + (longlong)*(int *)(param_1 + 0x250) * 2));
      uStack_3b8 = uVar17;
      iVar11 = FUN_130001030(param_1,uVar22,uVar25,uVar18);
      if (-1 < iVar11) goto code_r0x00013005e0f0;
    }
    uVar21 = func_0x00013006199a(&UNK_130151c50,0xc,iVar11);
    FUN_13000cbe0(&UNK_13014e580,uVar21);
    goto code_r0x00013005e0f0;
  case 0x4e:
    lStack_318 = 0;
    uStack_310 = 0;
    uStack_308 = 0;
    uStack_2fe = 0;
    uStack_2fc = 0;
    uStack_26c = 0xffffffff;
    uStack_2f0 = _UNK_13006a6f0;
    uStack_2e8 = _UNK_13006a6f8;
    uStack_2e0 = _UNK_13006a6f0;
    uStack_2d8 = _UNK_13006a6f8;
    uStack_2d0 = _UNK_13006a6f0;
    uStack_2c8 = _UNK_13006a6f8;
    uStack_2c0 = _UNK_13006a6f0;
    uStack_2b8 = _UNK_13006a6f8;
    uStack_2b0 = _UNK_13006a6f0;
    uStack_2a8 = _UNK_13006a6f8;
    uStack_2a0 = _UNK_13006a6f0;
    uStack_298 = _UNK_13006a6f8;
    uStack_290 = _UNK_13006a6f0;
    uStack_288 = _UNK_13006a6f8;
    uStack_280 = _UNK_13006a6f0;
    uStack_278 = _UNK_13006a6f8;
    uStack_2f8 = func_0x0001300619e2(0);
    uStack_320 = *param_3;
    if (1 < uStack_320) {
      lStack_328 = uStack_320 - 1;
      uStack_300 = 0x107;
      uStack_270 = 6;
      uStack_2fd = (undefined1)param_3[1];
      func_0x0001300619e8(&lStack_328,&UNK_13014e478,0,0xd);
      func_0x0001300619f4(uStack_2f8,param_3[2]);
      func_0x0001300617ba(0,0x20,uStack_2f8);
      func_0x0001300617ba(0,0x1d,uStack_2f8);
      func_0x0001300617ba(0,0x1f,uStack_2f8);
    }
    goto code_r0x00013005e0f0;
  case 0x4f:
    puVar27 = (undefined8 *)*param_3;
    if (((((ushort)param_3[1] < 0x1d) &&
         (plVar4 = *(longlong **)(param_1 + 0x390 + (ulonglong)(ushort)param_3[1] * 8),
         plVar4 != (longlong *)0x0)) && (cVar8 = (**(code **)(*plVar4 + 8))(plVar4), cVar8 != '\0'))
       && (puVar27 != (undefined8 *)0x0)) {
      uVar21 = (**(code **)*plVar4)(plVar4);
      *puVar27 = uVar21;
    }
    break;
  case 0x50:
    FUN_130051930(param_1,*param_3);
    break;
  case 0x51:
    FUN_130051970(param_1,*param_3,param_3[1]);
    break;
  case 0x52:
    FUN_130056660(*param_3,param_3[1],param_3[2]);
    break;
  case 0x53:
code_r0x00013005ee9a:
    uStack_3b8 = (ulonglong)uVar6 << 8;
    FUN_13004a9d0(param_1,param_3[1],(int)param_3[2],*param_3);
    break;
  case 0x56:
    FUN_13004aac0(param_1);
    goto code_r0x00013005e0f0;
  case 0x5b:
    if (*param_3 != 0) {
      FUN_13005f9e0(param_1,*param_3,param_3[1]);
    }
    break;
  case 0x5c:
    FUN_13004ce60(param_1,param_3[1],*param_3);
    break;
  case 0x5d:
    if ((*param_3 == 0x45485f5041525345) && (param_3[1] != 0)) {
      *(ulonglong *)(param_1 + 0x6e8) = param_3[1];
    }
    goto code_r0x00013005e0f0;
  case 0x5e:
    FUN_13001b640(*param_3);
    goto code_r0x00013005e0f0;
  case 0x5f:
    func_0x0001300613dc(&uStack_380,&UNK_130067e58,0,0);
    *(ulonglong *)(param_1 + 0x1d8) = uStack_380;
    func_0x0001300613dc(&uStack_380,&UNK_130151e60,0,0);
    *(ulonglong *)(param_1 + 600) = uStack_380;
    func_0x0001300613dc(&uStack_380,&UNK_130067e98,0,0);
    *(ulonglong *)(param_1 + 0x658) = uStack_380;
    func_0x0001300613dc(&uStack_380,&UNK_1300679e8,0,0);
    *(ulonglong *)(param_1 + 0x640) = uStack_380;
code_r0x00013005e0f0:
    break;
  case 0x60:
    if (*param_3 != *(ulonglong *)(param_1 + 600)) {
      uStack_3a8 = (ulonglong)(int)param_3[4];
      uStack_3b0 = param_3[3];
      uStack_3b8 = param_3[2];
      FUN_13001c8b0(param_1,param_3[5],*param_3,(char)param_3[1]);
    }
    break;
  case 99:
    FUN_130056e00(*param_3,param_3[1],param_3[2],param_3[3]);
    break;
  case 100:
    puVar5 = (undefined4 *)*param_3;
    sVar2 = *(short *)(param_3[1] + 0x18);
    if ((sVar2 == 0x5c) && (*(char *)(param_3[1] + 0x51) == '\x04')) {
      *puVar5 = 0;
    }
    else if (sVar2 == 6) {
      *puVar5 = 0;
    }
    else if (sVar2 == 0x7a) {
      *puVar5 = 1;
    }
    else if (sVar2 == 0x8f) {
      *puVar5 = 1;
    }
    else if (sVar2 == 0xd1) {
      *puVar5 = 2;
    }
  }
code_r0x00013005e0f3:
  FUN_130061b70(uStack_48 ^ (ulonglong)auStack_3d8);
  return;
}

