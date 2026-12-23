// requested: set_segment_cmt
// resolved: set_segment_cmt @ 100084920


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_segment_cmt(undefined8 *param_1,char *param_2,byte param_3)

{
  longlong lVar1;
  char cVar2;
  uint uVar3;
  undefined8 uVar4;
  longlong lVar5;
  ulonglong uVar6;
  ulonglong *puVar7;
  ulonglong *puVar8;
  char *pcVar9;
  undefined8 *puVar10;
  ulonglong *puVar11;
  uint uVar12;
  int iVar13;
  ulonglong *puVar14;
  char *pcVar15;
  char *pcVar16;
  uint uVar17;
  undefined1 auStack_a8 [32];
  uint uStack_88;
  undefined8 uStack_78;
  ulonglong uStack_70;
  undefined8 uStack_68;
  undefined1 auStack_60 [8];
  ulonglong uStack_58;
  ulonglong uStack_50;
  
                    /* 0x84920  1682  set_segment_cmt */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  puVar10 = (undefined8 *)(lVar1 + 0x538);
  uStack_50 = _DAT_101fb7140 ^ (ulonglong)auStack_a8;
  if (((param_1 == (undefined8 *)0x0) || (param_2 == (char *)0x0)) ||
     (*(longlong *)(lVar1 + 0x558) == 0)) goto code_r0x00010013df9c;
  uVar17 = (uint)param_3;
  uStack_88 = (uint)param_3;
  uStack_78 = CONCAT44(uStack_78._4_4_,uStack_88);
  FUN_10006c370(0x38,*(undefined4 *)(lVar1 + 0x560),param_1,param_2);
  uVar4 = ea2node(*param_1);
  uVar12 = 0x43;
  if (param_3 != 0) {
    uVar12 = 0x52;
  }
  if (*param_2 == '\0') {
    uStack_88 = uVar12;
    lVar5 = netnode_supval(*puVar10,uVar4,0,0);
    if (0 < lVar5) {
      uStack_88 = uVar12;
      uVar6 = netnode_supval(*puVar10,uVar4,auStack_60,0x10);
      if (uVar6 < 8) {
code_r0x00010013df34:
        uStack_70 = 0xffffffffffffffff;
      }
      else {
        puVar14 = (ulonglong *)(auStack_60 + uVar6);
        cVar2 = func_0x0001003b6bc0();
        uVar17 = 0xffffffff;
        if (cVar2 == '\0') {
          puVar11 = &uStack_58;
          puVar7 = &uStack_58;
          uVar6 = 0xffffffffffffffff;
          if (&uStack_58 <= puVar14) {
            uVar6 = CONCAT44(auStack_60._4_4_,auStack_60._0_4_);
          }
        }
        else {
          puVar11 = (ulonglong *)(auStack_60 + 4);
          uVar3 = 0xffffffff;
          if (auStack_60 + 4 <= puVar14) {
            uVar3 = auStack_60._0_4_;
          }
          puVar7 = (ulonglong *)(auStack_60 + 4);
          uVar6 = (ulonglong)uVar3;
        }
        puVar8 = (ulonglong *)auStack_60;
        if (puVar7 <= puVar14) {
          puVar8 = puVar11;
        }
        if (uVar6 != 0x1020304) goto code_r0x00010013df34;
        cVar2 = func_0x0001003b6bc0();
        if (cVar2 == '\0') {
          puVar11 = puVar8 + 1;
          uStack_70 = 0xffffffffffffffff;
          if ((puVar8 <= puVar11) && (puVar11 <= puVar14)) {
            uStack_70 = *puVar8;
            puVar8 = puVar11;
          }
        }
        else {
          puVar11 = (ulonglong *)((longlong)puVar8 + 4);
          if ((puVar8 <= puVar11) && (puVar11 <= puVar14)) {
            uVar17 = (uint)*puVar8;
            puVar8 = puVar11;
          }
          uStack_70 = (ulonglong)uVar17;
        }
        if (puVar8 < puVar14) goto code_r0x00010013df34;
        if (uStack_70 != 0xffffffffffffffff) {
          netnode_kill(&uStack_70);
        }
      }
      cVar2 = func_0x000100364590(*puVar10,uVar4,uVar12);
      if (cVar2 == '\0') goto code_r0x00010013df9c;
      uVar17 = (uint)uStack_78;
    }
  }
  else {
    uVar6 = func_0x0001015f0e20(param_2);
    if (uVar6 < 0x3ff) {
      uStack_88 = uVar12;
      cVar2 = netnode_supset(*puVar10,uVar4,param_2,uVar6 + 1);
      if (cVar2 == '\0') goto code_r0x00010013df9c;
    }
    else {
      uStack_78 = 0xffffffffffffffff;
      netnode_check(&uStack_78,0,0,1);
      uStack_68 = uStack_78;
      uStack_70 = 0x1020304;
      uStack_88 = uVar12;
      netnode_supset(*puVar10,uVar4,&uStack_70,0x10);
      iVar13 = 0;
      pcVar15 = param_2;
      while( true ) {
        pcVar9 = (char *)func_0x0001015f0dd2(pcVar15,10);
        if (pcVar9 == (char *)0x0) {
          pcVar9 = (char *)func_0x0001015f0dd2(pcVar15,0);
        }
        lVar5 = (longlong)iVar13;
        iVar13 = iVar13 + 1;
        uStack_88 = 0x53;
        pcVar16 = "";
        if (pcVar9 != pcVar15) {
          pcVar16 = pcVar15;
        }
        cVar2 = netnode_supset(uStack_78,lVar5,pcVar16);
        if (cVar2 == '\0') goto code_r0x00010013df9c;
        if (*pcVar9 == '\0') break;
        pcVar15 = pcVar9 + 1;
      }
    }
  }
  uStack_88 = uVar17;
  FUN_10006c370(0x39,*(undefined4 *)(lVar1 + 0x560),param_1,param_2);
code_r0x00010013df9c:
  FUN_1015efaf0(uStack_50 ^ (ulonglong)auStack_a8);
  return;
}

