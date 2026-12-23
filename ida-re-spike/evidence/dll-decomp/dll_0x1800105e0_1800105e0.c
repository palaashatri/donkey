// requested: 0x1800105e0
// resolved: FUN_1800105e0 @ 1800105e0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_1800105e0(longlong param_1,int param_2)

{
  undefined8 uVar1;
  char cVar2;
  undefined1 uVar3;
  byte bVar4;
  int iVar5;
  undefined8 *puVar6;
  longlong lVar7;
  undefined *puVar8;
  longlong lVar9;
  uint uVar10;
  undefined1 auStack_8c8 [32];
  longlong *plStack_8a8;
  int iStack_8a0;
  undefined **ppuStack_898;
  undefined *puStack_890;
  longlong lStack_888;
  undefined8 uStack_880;
  undefined8 uStack_878;
  undefined *puStack_870;
  longlong lStack_868;
  undefined8 uStack_860;
  undefined *puStack_858;
  longlong lStack_850;
  undefined8 uStack_848;
  undefined4 uStack_840;
  char cStack_83c;
  undefined8 uStack_838;
  undefined *puStack_830;
  undefined8 *puStack_828;
  undefined8 *puStack_820;
  undefined *puStack_818;
  longlong alStack_808 [44];
  longlong alStack_6a8 [3];
  int iStack_690;
  undefined2 uStack_68c;
  undefined4 auStack_688 [323];
  ulonglong uStack_17c;
  undefined8 uStack_174;
  undefined8 uStack_16c;
  undefined4 uStack_164;
  undefined1 auStack_158 [272];
  ulonglong uStack_48;
  
  uStack_48 = _DAT_180089e80 ^ (ulonglong)auStack_8c8;
  ppuStack_898 = (undefined **)((ulonglong)ppuStack_898 & 0xffffffff00000000);
  FUN_18000a9e0();
  if ((*(byte *)(param_1 + 0x10a) & 8) == 0) goto code_r0x000180010d93;
  puStack_870 = (undefined *)0x0;
  lStack_868 = 0;
  uStack_860 = 0;
  ppuStack_898 = &puStack_858;
  puStack_858 = (undefined *)0x0;
  lStack_850 = 0;
  uStack_848 = 0;
  FUN_180006310(&puStack_858,&UNK_1800715cc,6);
  uStack_840 = 0;
  puVar6 = (undefined8 *)func_0x000180069a0c(0);
  puStack_890 = (undefined *)0x0;
  lStack_888 = 0;
  uStack_880 = 0;
  ppuStack_898 = (undefined **)CONCAT44(ppuStack_898._4_4_,1);
  func_0x0001800699ee(&puStack_890,*puVar6);
  uVar1 = uStack_880;
  lVar9 = lStack_888;
  puVar8 = puStack_890;
  puStack_890 = (undefined *)0x0;
  lStack_888 = 0;
  uStack_880 = 0;
  if (puStack_870 != (undefined *)0x0) {
    lStack_868 = 0;
    func_0x00018006987a(puStack_870);
  }
  puStack_870 = puVar8;
  lStack_868 = lVar9;
  uStack_860 = uVar1;
  if (puStack_890 != (undefined *)0x0) {
    lStack_888 = 0;
    func_0x00018006987a();
  }
  cVar2 = func_0x000180069a00(*puVar6,&UNK_1800715cc);
  cStack_83c = cVar2 == '\0';
  func_0x0001800699e8(*puVar6,&UNK_1800715cc);
  uStack_878 = 0;
  uStack_838 = 0;
  lVar9 = 0;
  alStack_6a8[0] = 0;
  alStack_6a8[1] = 0;
  alStack_6a8[2] = 0;
  uStack_68c = 0;
  func_0x00018006b098(auStack_688,0,0x50c);
  uStack_17c = 0;
  uStack_174 = 0;
  uStack_16c = 0;
  uStack_164 = 0;
  iStack_690 = -1;
  if (param_2 == 0) {
    lVar7 = FUN_180006200(0,&UNK_180070ce8,&UNK_1800715d8);
    if (lVar7 != 0) {
      ppuStack_898 = (undefined **)FUN_180069ed8(0x28);
      if (ppuStack_898 == (undefined **)0x0) {
        lVar9 = 0;
      }
      else {
        lVar9 = FUN_180002760(ppuStack_898,lVar7);
      }
      puVar8 = &UNK_180071f36;
      if (*(longlong *)(lVar9 + 0x18) != 0) {
        puVar8 = *(undefined **)(lVar9 + 0x10);
      }
      iStack_690 = FUN_1800082c0(puVar8);
    }
code_r0x000180010cb8:
    FUN_1800027d0(alStack_808);
    plStack_8a8 = alStack_6a8;
    iStack_8a0 = param_2;
    alStack_808[0] = lVar9;
    FUN_180005950(param_1,alStack_808,uStack_878,uStack_838);
    FUN_180003b40(alStack_808);
  }
  else {
    if (param_2 == 1) {
      func_0x0001800698e0(0x61,auStack_158,0x104);
      lVar7 = func_0x00018006b0bc(auStack_158);
      if (lVar7 == 0) {
        alStack_6a8[1] = 0;
      }
      else {
        FUN_180006310(alStack_6a8,auStack_158,lVar7);
      }
      iVar5 = func_0x0001800698da(5);
      iStack_690 = iVar5;
      lVar7 = func_0x0001800699ca();
      uVar3 = func_0x0001800698e6(3,0x20);
      uStack_68c = CONCAT11(uStack_68c._1_1_,uVar3);
      if (iVar5 == 0x19) {
        bVar4 = func_0x0001800698e6(3,4);
        uVar10 = 0;
        switch(*(undefined4 *)(lVar7 + 4)) {
        case 0:
          uStack_17c = (ulonglong)((uint)bVar4 * 0x1000000 + 7);
          break;
        case 2:
          uStack_17c = 0xf;
          break;
        case 7:
          uStack_17c = 6;
          break;
        case 0xc:
          uStack_17c = 8;
          break;
        case 0xd:
          uVar10 = (uint)bVar4 * 0x1000000 + 0xc;
        default:
          uStack_17c = (ulonglong)uVar10;
          break;
        case 0xf:
          uStack_17c = (ulonglong)((uint)bVar4 * 0x1000000 + 0x12);
          break;
        case 0x17:
          uStack_17c = 0xe;
          break;
        case 0x19:
          uStack_17c = 0xb;
        }
      }
      else {
        auStack_688[0] = *(undefined4 *)(lVar7 + 4);
      }
      cVar2 = FUN_18000a2d0(alStack_6a8);
      if (cVar2 != '\0') {
        puStack_890 = (undefined *)0x0;
        lStack_888 = 0;
        uStack_880 = 0;
        cVar2 = FUN_180007ec0(param_1 + 0x78,&puStack_890,alStack_6a8,0);
        if (cVar2 != '\0') {
          ppuStack_898 = (undefined **)FUN_180069ed8(0x28);
          if (ppuStack_898 == (undefined **)0x0) {
            lVar9 = 0;
          }
          else {
            puVar8 = &UNK_180071f36;
            if (lStack_888 != 0) {
              puVar8 = puStack_890;
            }
            lVar9 = FUN_180002760(ppuStack_898,puVar8);
          }
        }
        if (puStack_890 != (undefined *)0x0) {
          lStack_888 = 0;
          func_0x00018006987a();
        }
      }
      goto code_r0x000180010cb8;
    }
    if (param_2 == 3) {
      puStack_890 = (undefined *)0x0;
      lStack_888 = 0;
      uStack_880 = 0;
      ppuStack_898 = (undefined **)0xffffffffffffffff;
      func_0x0001800698fe(&ppuStack_898,&UNK_1800715b0,0,1);
      lVar7 = func_0x000180069910(ppuStack_898,&puStack_890,1,0x53);
      if (lVar7 != -1) {
        uStack_878 = func_0x000180069904(ppuStack_898,2,0x41);
        ppuStack_898 = (undefined **)FUN_180069ed8(0x28);
        if (ppuStack_898 == (undefined **)0x0) {
          lVar9 = 0;
        }
        else {
          puVar8 = &UNK_180071f36;
          if (lStack_888 != 0) {
            puVar8 = puStack_890;
          }
          lVar9 = FUN_180002760(ppuStack_898,puVar8);
        }
        puVar8 = &UNK_180071f36;
        if (*(longlong *)(lVar9 + 0x18) != 0) {
          puVar8 = *(undefined **)(lVar9 + 0x10);
        }
        iStack_690 = FUN_1800082c0(puVar8);
      }
      if (puStack_890 != (undefined *)0x0) {
        lStack_888 = 0;
        func_0x00018006987a();
      }
      goto code_r0x000180010cb8;
    }
    if (param_2 != 4) {
      if (param_2 == 5) {
        puStack_890 = (undefined *)0x0;
        lStack_888 = 0;
        uStack_880 = 0;
        ppuStack_898 = (undefined **)0xffffffffffffffff;
        func_0x0001800698fe(&ppuStack_898,&UNK_1800715b0,0,1);
        lVar7 = func_0x000180069910(ppuStack_898,&puStack_890,1,0x53);
        if (lVar7 != -1) {
          puVar8 = &UNK_180071f36;
          if (lStack_888 != 0) {
            puVar8 = puStack_890;
          }
          puStack_830 = &UNK_180070da8;
          puStack_828 = &uStack_878;
          puStack_820 = &uStack_838;
          puStack_818 = puVar8;
          iVar5 = FUN_180012300(&puStack_830);
          if (iVar5 == 1) {
            ppuStack_898 = (undefined **)FUN_180069ed8(0x28);
            if (ppuStack_898 == (undefined **)0x0) {
              lVar9 = 0;
            }
            else {
              puVar8 = &UNK_180071f36;
              if (lStack_888 != 0) {
                puVar8 = puStack_890;
              }
              lVar9 = FUN_180002760(ppuStack_898,puVar8);
            }
            puVar8 = &UNK_180071f36;
            if (*(longlong *)(lVar9 + 0x18) != 0) {
              puVar8 = *(undefined **)(lVar9 + 0x10);
            }
            iStack_690 = FUN_1800082c0(puVar8);
          }
          else {
            FUN_180006ce0(&UNK_180070df8,puVar8);
          }
        }
        if (puStack_890 != (undefined *)0x0) {
          lStack_888 = 0;
          func_0x00018006987a();
        }
      }
      else if ((*(uint *)debug_exref & 0x400000) != 0) {
        FUN_180056ea0(&UNK_180071600,param_2);
      }
      goto code_r0x000180010cb8;
    }
    puStack_890 = (undefined *)0x0;
    lStack_888 = 0;
    uStack_880 = 0;
    ppuStack_898 = (undefined **)0xffffffffffffffff;
    func_0x0001800698fe(&ppuStack_898,&UNK_1800715b0,0,1);
    lVar9 = func_0x000180069910(ppuStack_898,&puStack_890,1,0x53);
    if (lVar9 != -1) {
      puVar8 = &UNK_180071f36;
      if (lStack_888 != 0) {
        puVar8 = puStack_890;
      }
      FUN_18000a560(param_1,puVar8);
    }
    if (puStack_890 != (undefined *)0x0) {
      lStack_888 = 0;
      func_0x00018006987a();
    }
  }
  if (alStack_6a8[0] != 0) {
    alStack_6a8[1] = 0;
    func_0x00018006987a();
    alStack_6a8[0] = 0;
    alStack_6a8[2] = 0;
  }
  puVar6 = (undefined8 *)func_0x000180069a0c(uStack_840);
  puVar8 = &UNK_180071f36;
  if (lStack_868 != 0) {
    puVar8 = puStack_870;
  }
  func_0x0001800699e8(*puVar6,puVar8);
  if (cStack_83c != '\0') {
    puVar8 = &UNK_180071f36;
    if (lStack_850 != 0) {
      puVar8 = puStack_858;
    }
    func_0x000180069a06(*puVar6,puVar8);
  }
  if (puStack_858 != (undefined *)0x0) {
    lStack_850 = 0;
    func_0x00018006987a();
    puStack_858 = (undefined *)0x0;
    uStack_848 = 0;
  }
  if (puStack_870 != (undefined *)0x0) {
    lStack_868 = 0;
    func_0x00018006987a();
  }
code_r0x000180010d93:
  FUN_18006a090(uStack_48 ^ (ulonglong)auStack_8c8);
  return;
}

