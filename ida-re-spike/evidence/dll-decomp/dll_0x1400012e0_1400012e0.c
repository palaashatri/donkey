// requested: 0x1400012e0
// resolved: FUN_1400012e0 @ 1400012e0


undefined8 FUN_1400012e0(undefined8 param_1,longlong param_2,undefined8 param_3)

{
  int iVar1;
  longlong *plVar2;
  char cVar3;
  int iVar4;
  undefined8 uVar5;
  undefined8 uVar6;
  int *piVar7;
  undefined *puVar8;
  longlong lVar9;
  longlong lVar10;
  undefined8 *puVar11;
  longlong *plVar12;
  char *pcVar13;
  undefined8 *puVar14;
  undefined8 *puVar15;
  ulonglong in_stack_ffffffffffffff68;
  undefined *puStack_68;
  char cStack_60;
  undefined8 *puStack_58;
  undefined8 *puStack_50;
  undefined8 *puStack_48;
  undefined8 *puStack_40;
  undefined8 *puStack_38;
  undefined8 *puStack_30;
  
  uVar5 = func_0x000140037530();
  uVar6 = func_0x000140037536();
  lVar9 = lRam000000014004b220;
  if (lRam000000014004b220 == 0) {
    if (iRam000000014004b228 == 0) {
      puStack_68 = (undefined *)FUN_1400377fc(0x360);
      if (puStack_68 == (undefined *)0x0) {
        lRam000000014004b220 = lVar9;
      }
      else {
        in_stack_ffffffffffffff68 = in_stack_ffffffffffffff68 & 0xffffffff00000000;
        lRam000000014004b220 =
             func_0x000140005c30(puStack_68,uVar6,param_3,0,in_stack_ffffffffffffff68,
                                 0xffffffffffffffff);
      }
      cVar3 = FUN_14001fbc0(lRam000000014004b220,0,0);
      lVar10 = lRam000000014004b220;
      if (cVar3 == '\0') {
        if (lRam000000014004b220 != 0) {
          FUN_140007310(lRam000000014004b220);
          func_0x000140037840(lVar10,0x360);
        }
        iRam000000014004b228 = 1;
        lRam000000014004b220 = lVar9;
      }
      else if (lRam000000014004b220 != 0) goto code_r0x000140001866;
    }
    puVar14 = (undefined8 *)0x0;
    if (puRam000000014004b230 == (undefined8 *)0x0) {
      puStack_68 = (undefined *)FUN_1400377fc(0x208);
      if (puStack_68 == (undefined *)0x0) {
        puRam000000014004b230 = puVar14;
      }
      else {
        in_stack_ffffffffffffff68 = in_stack_ffffffffffffff68 & 0xffffffff00000000;
        puRam000000014004b230 =
             (undefined8 *)
             func_0x0001400061e0(puStack_68,uVar6,param_3,0,in_stack_ffffffffffffff68,0,0,0,0);
      }
      cVar3 = FUN_1400207a0(puRam000000014004b230);
      puVar11 = puRam000000014004b230;
      if (cVar3 == '\0') goto code_r0x00014000158d;
    }
    puVar11 = puRam000000014004b230;
    while( true ) {
      iVar1 = *(int *)(puVar11 + 10);
      if ((iRam000000014004b240 != 0) && (iVar1 <= iRam000000014004b240)) goto code_r0x00014000158d;
      puStack_58 = puVar14;
      puStack_50 = puVar14;
      puStack_48 = puVar14;
      puStack_40 = puVar14;
      puStack_38 = puVar14;
      puStack_30 = puVar14;
      if (iRam000000014004b244 < 1) break;
code_r0x0001400014da:
      if (iRam000000014004b244 < 4) {
        piVar7 = (int *)FUN_1400154d0();
        FUN_1400129b0(piVar7[1],piVar7[2],&puStack_40,&puStack_58,
                      in_stack_ffffffffffffff68 & 0xffffffffffffff00);
        if (iRam000000014004b244 == 0) {
          puVar8 = &UNK_1400431c0;
        }
        else if (iRam000000014004b244 == 1) {
          puVar8 = &UNK_1400431b0;
        }
        else {
          puVar8 = &UNK_140043360;
          if (iRam000000014004b244 == 2) {
            puVar8 = &UNK_140043080;
          }
        }
        puVar11 = (undefined8 *)&UNK_140043491;
        if (puStack_50 != (undefined8 *)0x0) {
          puVar11 = puStack_58;
        }
        puVar15 = (undefined8 *)&UNK_140043491;
        if (puStack_38 != (undefined8 *)0x0) {
          puVar15 = puStack_40;
        }
        FUN_140027a90(param_1,&UNK_140043378,puVar15,puVar11,puVar8);
        if ((*piVar7 == -0x31051202) || (*piVar7 == -0x30051202)) {
          uVar5 = 1;
        }
        else {
          uVar5 = 0;
        }
        lVar9 = FUN_14000c610(piVar7[1],piVar7[2],0,uVar5);
        if ((lVar9 == 0) || (lVar10 = func_0x0001400389ae(lVar9), lVar10 == 0)) {
          *(undefined8 *)(param_2 + 8) = 0;
        }
        else {
          FUN_14000b090(param_2,lVar9,lVar10);
        }
        iRam000000014004b244 = iRam000000014004b244 + 1;
        if (puStack_58 != (undefined8 *)0x0) {
          puStack_50 = puVar14;
          func_0x0001400372ea();
          puStack_58 = puVar14;
          puStack_48 = puVar14;
        }
        if (puStack_40 != (undefined8 *)0x0) {
          puStack_38 = puVar14;
          func_0x0001400372ea();
        }
        return 0x4019;
      }
      iRam000000014004b240 = iRam000000014004b240 + 1;
      iRam000000014004b244 = 0;
    }
    iVar4 = FUN_140016530(puVar11,iRam000000014004b240,0);
    if (((iVar4 != 3) &&
        (cVar3 = FUN_140027580(puRam000000014004b230,iRam000000014004b240,0,1), cVar3 != '\0')) &&
       ((*(int *)(puRam000000014004b230 + 0x16) == 2 ||
        (*(int *)(puRam000000014004b230 + 0x16) == 0xc)))) {
      puStack_68 = &UNK_14003c568;
      cStack_60 = '\0';
      FUN_140031c00(puRam000000014004b230,&puStack_68);
      puStack_68 = &UNK_14003ba58;
      if (cStack_60 != '\0') {
        puVar11 = puRam000000014004b230;
        goto code_r0x0001400014da;
      }
    }
    if (iVar1 == 0) {
      cVar3 = FUN_140027580(puRam000000014004b230,iRam000000014004b240,0,1);
      puVar11 = puRam000000014004b230;
      if (cVar3 == '\0') goto code_r0x00014000158d;
      piVar7 = (int *)FUN_1400154d0();
      FUN_1400129b0(piVar7[1],piVar7[2],&puStack_40,&puStack_58,
                    in_stack_ffffffffffffff68 & 0xffffffffffffff00);
      uVar5 = FUN_140014600(piVar7[3]);
      puVar11 = (undefined8 *)&UNK_140043491;
      if (puStack_50 != (undefined8 *)0x0) {
        puVar11 = puStack_58;
      }
      puVar15 = (undefined8 *)&UNK_140043491;
      if (puStack_38 != (undefined8 *)0x0) {
        puVar15 = puStack_40;
      }
      FUN_140027a90(param_1,&UNK_1400433a0,uVar5,puVar15,puVar11);
      if ((*piVar7 == -0x31051202) || (*piVar7 == -0x30051202)) {
        uVar5 = 1;
      }
      else {
        uVar5 = 0;
      }
      lVar9 = FUN_14000c610(piVar7[1],piVar7[2],0,uVar5);
      if ((lVar9 == 0) || (lVar10 = func_0x0001400389ae(lVar9), lVar10 == 0)) {
        *(undefined8 *)(param_2 + 8) = 0;
      }
      else {
        FUN_14000b090(param_2,lVar9,lVar10);
      }
      if (puStack_58 != (undefined8 *)0x0) {
        puStack_50 = puVar14;
        func_0x0001400372ea();
        puStack_58 = puVar14;
        puStack_48 = puVar14;
      }
      if (puStack_40 != (undefined8 *)0x0) {
        puStack_38 = puVar14;
        func_0x0001400372ea();
      }
      uVar5 = 0x4019;
    }
    else {
      if (plRam000000014004b238 == (longlong *)0x0) {
        plRam000000014004b238 = (longlong *)FUN_14000b9b0(uVar5,puRam000000014004b230,iVar1);
      }
      puVar11 = puRam000000014004b230;
      if ((ulonglong)plRam000000014004b238[1] <= (ulonglong)(longlong)iRam000000014004b240) {
code_r0x00014000158d:
        if (puVar11 != (undefined8 *)0x0) {
          (**(code **)*puVar11)(puVar11,1);
        }
        plVar2 = plRam000000014004b238;
        puRam000000014004b230 = (undefined8 *)0x0;
        if (plRam000000014004b238 != (longlong *)0x0) {
          if (*plRam000000014004b238 != 0) {
            lVar9 = plRam000000014004b238[1];
            if (lVar9 != 0) {
              lVar10 = 0;
              do {
                plVar12 = (longlong *)(*plVar2 + lVar10);
                if (plVar12[3] != 0) {
                  plVar12[4] = 0;
                  func_0x0001400372ea();
                  plVar12[3] = 0;
                  plVar12[5] = 0;
                }
                if (*plVar12 != 0) {
                  plVar12[1] = 0;
                  func_0x0001400372ea();
                  *plVar12 = 0;
                  plVar12[2] = 0;
                }
                lVar10 = lVar10 + 0x40;
                lVar9 = lVar9 + -1;
              } while (lVar9 != 0);
            }
            plVar2[1] = 0;
            func_0x0001400372ea(*plVar2);
            *plVar2 = 0;
            plVar2[2] = 0;
          }
          func_0x0001400372ea(plVar2);
        }
        plRam000000014004b238 = (longlong *)0x0;
        return 0;
      }
      lVar9 = *plRam000000014004b238 + (longlong)iRam000000014004b240 * 0x40;
      FUN_140007ed0(param_1,lVar9);
      FUN_140007ed0(param_2,lVar9 + 0x18);
      uVar5 = 0x4019;
    }
  }
  else {
code_r0x000140001866:
    lVar9 = lRam000000014004b220;
    if (1 < iRam000000014004b240) {
      if (lRam000000014004b220 != 0) {
        FUN_140007310(lRam000000014004b220);
        func_0x000140037840(lVar9,0x360);
      }
      lRam000000014004b220 = 0;
      iRam000000014004b228 = 1;
      return 0;
    }
    for (pcVar13 = (char *)(lRam000000014004b220 + 0x17);
        (pcVar13 < (char *)(lRam000000014004b220 + 0x20) && (*pcVar13 == ' '));
        pcVar13 = pcVar13 + 1) {
    }
    if (pcVar13 == (char *)0x0) {
      return 0;
    }
    lVar9 = FUN_14000af40(pcVar13);
    if ((lVar9 == 0) || (lVar10 = func_0x0001400389ae(lVar9), lVar10 == 0)) {
      *(undefined8 *)(param_2 + 8) = 0;
    }
    else {
      FUN_14000b090(param_2,lVar9,lVar10);
    }
    if (iRam000000014004b240 == 0) {
      FUN_140027a90(param_1,&UNK_140043300,pcVar13);
      uVar5 = 0x4019;
    }
    else {
      FUN_140027a90(param_1,&UNK_140043330,pcVar13);
      uVar5 = 0xc019;
    }
  }
  iRam000000014004b240 = iRam000000014004b240 + 1;
  return uVar5;
}

