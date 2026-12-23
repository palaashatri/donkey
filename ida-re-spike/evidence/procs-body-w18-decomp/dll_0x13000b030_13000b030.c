// requested: 0x13000b030
// resolved: FUN_13000b030 @ 13000b030


longlong FUN_13000b030(longlong param_1,char *param_2,int param_3,longlong *param_4,char param_5)

{
  ushort *puVar1;
  ushort uVar2;
  bool bVar3;
  bool bVar4;
  bool bVar5;
  longlong lVar6;
  int iVar7;
  longlong lVar8;
  undefined **ppuVar9;
  ushort uVar10;
  ushort uVar11;
  longlong local_res10;
  longlong local_48;
  longlong local_40;
  longlong local_38;
  
  lVar8 = *(longlong *)(param_1 + 0x98);
  local_38 = *(longlong *)(param_1 + 0xb0);
  local_40 = *(longlong *)(param_1 + 0xa8);
  local_48 = *(longlong *)(param_1 + 0xa0);
  local_res10 = lVar8;
  if (param_2 == (char *)0x0) {
    uVar2 = *(ushort *)(param_1 + 0xb8);
    bVar3 = false;
    if ((local_48 != -1) || ((uVar2 & 2) != 0)) {
      bVar3 = true;
    }
    bVar4 = false;
    if ((local_40 != -1) || ((uVar2 & 4) != 0)) {
      bVar4 = true;
    }
    bVar5 = false;
    if ((local_38 != -1) || ((uVar2 & 8) != 0)) {
      bVar5 = true;
    }
    iVar7 = FUN_130009610("HELP\nV850 specific options\n\n Allow hidden R1 modifications\n\n       Allow hidden modification of the R1 register in macros\nENDHELP\nNEC V850x analyzer options\n%/\n <CALLT ~B~ase pointer     :$::18::>\n <~G~lobal Pointer address :$1::18::>\n <~T~ext Pointer address   :$2::18::>\n <~E~lement Pointer address:$3::18::>\n\n <Allow ~h~idden R1 modifications:C>\n <GP is ~c~allee-saved:C11>\n <TP is c~a~llee-saved:C12>\n <EP is ca~l~lee-saved:C13>\n <R~2~ is callee-saved:C>>\n\n\n"
                          ,FUN_13000abb0,&local_res10,&local_48);
    if (iVar7 != 1) {
      return 0;
    }
    uVar10 = *(ushort *)(param_1 + 0xb8) | 1;
    if ((uVar2 & 1) == 0) {
      uVar10 = *(ushort *)(param_1 + 0xb8) & 0xfffe;
    }
    uVar11 = uVar10 | 2;
    if (!bVar3) {
      uVar11 = uVar10 & 0xfffd;
    }
    uVar10 = uVar11 | 4;
    if (!bVar4) {
      uVar10 = uVar11 & 0xfffb;
    }
    uVar11 = uVar10 | 8;
    if (!bVar5) {
      uVar11 = uVar10 & 0xfff7;
    }
    if ((uVar2 & 0x10) == 0) {
      uVar11 = uVar11 & 0xffef;
    }
    else {
      uVar11 = uVar11 | 0x10;
    }
    *(ushort *)(param_1 + 0xb8) = uVar11;
LAB_13000b2c2:
    lVar8 = local_res10;
  }
  else {
    ppuVar9 = &PTR_s_V850_MACRO_HIDDEN_R1_13001c000;
    do {
      iVar7 = strcmp(*ppuVar9,param_2);
      if (iVar7 == 0) {
        lVar8 = cfgopt_t__apply3(ppuVar9,0,param_3,param_4,param_1);
        if (lVar8 != 0) {
          return lVar8;
        }
        goto LAB_13000b2c2;
      }
      ppuVar9 = ppuVar9 + 5;
    } while (ppuVar9 != (undefined **)"V850_MACRO_HIDDEN_R1");
    iVar7 = strcmp(param_2,"V850_CTBP_EA");
    if (iVar7 == 0) {
      if (param_3 != 2) {
        return 2;
      }
      local_res10 = *param_4;
      lVar8 = local_res10;
    }
    else {
      iVar7 = strcmp(param_2,"V850_GP_EA");
      if (iVar7 == 0) {
        if (param_3 != 2) {
          return 2;
        }
        local_48 = *param_4;
      }
      else {
        iVar7 = strcmp(param_2,"V850_TP_EA");
        if (iVar7 == 0) {
          if (param_3 != 2) {
            return 2;
          }
          local_40 = *param_4;
        }
        else {
          iVar7 = strcmp(param_2,"V850_EP_EA");
          if (iVar7 != 0) {
            return 1;
          }
          if (param_3 != 2) {
            return 2;
          }
          local_38 = *param_4;
        }
      }
    }
  }
  if (lVar8 != *(longlong *)(param_1 + 0x98)) {
    *(longlong *)(param_1 + 0x98) = lVar8;
    set_default_sreg_value(0,0x86,lVar8);
  }
  lVar8 = local_48;
  if (local_48 != *(longlong *)(param_1 + 0xa0)) {
    *(longlong *)(param_1 + 0xa0) = local_48;
    set_default_sreg_value(0,0x84,local_48);
  }
  lVar6 = local_40;
  puVar1 = (ushort *)(param_1 + 0xb8);
  if (lVar8 != -1) {
    *puVar1 = *puVar1 | 2;
  }
  if (local_40 != *(longlong *)(param_1 + 0xa8)) {
    *(longlong *)(param_1 + 0xa8) = local_40;
    set_default_sreg_value(0,0x85,local_40);
  }
  lVar8 = local_38;
  if (lVar6 != -1) {
    *puVar1 = *puVar1 | 4;
  }
  if (local_38 != *(longlong *)(param_1 + 0xb0)) {
    *(longlong *)(param_1 + 0xb0) = local_38;
    set_default_sreg_value(0,0x87,local_38);
  }
  if (lVar8 != -1) {
    *(ushort *)(param_1 + 0xb8) = *(ushort *)(param_1 + 0xb8) | 8;
  }
  if (param_5 != '\0') {
    FUN_13000ae20(param_1);
  }
  return 0;
}

