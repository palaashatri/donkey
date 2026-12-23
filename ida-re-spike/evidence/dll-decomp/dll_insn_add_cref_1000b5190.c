// requested: insn_add_cref
// resolved: insn_add_cref @ 1000b5190


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void insn_add_cref(longlong param_1,ulonglong param_2,int param_3,uint param_4)

{
  longlong *plVar1;
  undefined8 *puVar2;
  code *pcVar3;
  char cVar4;
  int iVar5;
  longlong *plVar6;
  undefined8 uVar7;
  undefined8 uVar8;
  longlong lVar9;
  longlong lVar10;
  longlong lVar11;
  ulonglong *puVar12;
  ulonglong uVar13;
  ulonglong uVar14;
  uint uVar15;
  ulonglong uVar16;
  longlong *plVar17;
  bool bVar18;
  ushort uVar19;
  byte bVar20;
  undefined1 auStack_228 [32];
  undefined1 uStack_208;
  undefined8 uStack_1f8;
  undefined1 uStack_1f0;
  longlong alStack_1e0 [3];
  undefined1 auStack_1c8 [368];
  ulonglong uStack_58;
  
                    /* 0xb5190  952  insn_add_cref */
  if ((param_3 != 0) &&
     (uVar14 = get_name_base_ea((longlong)param_3 + *(longlong *)(param_1 + 0x10)),
     uVar14 != param_2)) {
    param_4 = param_4 | 0x40;
    param_2 = uVar14;
  }
  uVar14 = *(ulonglong *)(param_1 + 0x10);
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_228;
  if ((uVar14 == 0xffffffffffffffff) || (param_2 == 0xffffffffffffffff)) goto code_r0x0001000b0c09;
  uVar16 = 0x100000000;
  if (*(int *)(puVar2[3] + 0x18) == 8) {
    uVar16 = 0xffffffffffffffff;
  }
  if (uVar16 <= param_2) goto code_r0x0001000b0c09;
  bVar18 = false;
  if (uVar14 == puVar2[0xe0]) {
    bVar20 = (byte)param_4 & 0x1f;
    if (bVar20 == 0x15) {
      bVar18 = (bool)(*(byte *)(puVar2 + 0xe3) & 1);
      if (bVar18 != false) {
        *(byte *)(puVar2 + 0xe3) = *(byte *)(puVar2 + 0xe3) | 0x80;
      }
    }
    else {
      plVar1 = (longlong *)puVar2[0xe1];
      plVar6 = (longlong *)plVar1[1];
      cVar4 = *(char *)((longlong)plVar6 + 0x19);
      plVar17 = plVar1;
      while (cVar4 == '\0') {
        if ((ulonglong)plVar6[4] < param_2) {
          plVar6 = plVar6 + 2;
        }
        else {
          plVar17 = plVar6;
        }
        plVar6 = (longlong *)*plVar6;
        cVar4 = *(char *)((longlong)plVar6 + 0x19);
      }
      if (((*(char *)((longlong)plVar17 + 0x19) == '\0') && ((ulonglong)plVar17[4] <= param_2)) &&
         (plVar17 != plVar1)) {
        bVar18 = (*(byte *)(plVar17 + 5) & 0x1f) == bVar20;
        if (bVar18) {
          *(byte *)(plVar17 + 5) = bVar20 | 0x80;
        }
        else {
          FUN_10002abc0(puVar2 + 0xe1);
        }
      }
    }
  }
  uVar16 = FUN_10006d8f0(puVar2,uVar14,4);
  if ((uVar16 >> 10 & 1) == 0) {
    FUN_10004c210(&UNK_101995ae0,uVar14,param_2);
    cVar4 = FUN_1001da1c0(*puVar2,0x2d,0x10);
    if (cVar4 != '\0') {
      if (under_debugger == '\0') {
        interr(0x550);
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
    goto code_r0x0001000b0c09;
  }
  uVar7 = FUN_10006ac40(puVar2,uVar14);
  uVar8 = FUN_10006ac40(puVar2,param_2);
  if ((param_4 & 0xffffffdf) == 0x15) {
    param_4 = 0x15;
  }
  else if (((param_4 & 0x20) == 0) &&
          (uVar16 = netnode_charval(uVar7,uVar8,0x78), (uVar16 & 0x20) != 0))
  goto code_r0x0001000b0c09;
  if ((bVar18 == false) && (lVar9 = FUN_10004bce0(0x3f,uVar14,param_2,param_4), lVar9 < 0))
  goto code_r0x0001000b0c09;
  lVar9 = FUN_10013ab00(puVar2 + 0xa7,param_2);
  if (lVar9 == 0) goto code_r0x0001000b0bf7;
  FUN_1000b7020(puVar2,param_2);
  if (((((param_4 - 0x11 & 0xfffffff9) == 0) && (param_4 != 0x17)) &&
      ((*(uint *)(puVar2[2] + 8) & 0x40000) != 0)) &&
     ((*(char *)(lVar9 + 0xb8) != '\x01' &&
      (lVar10 = FUN_10013ab00(puVar2 + 0xa7,uVar14), lVar10 != lVar9)))) {
    uVar7 = *(undefined8 *)(lVar9 + 0x30);
    lVar10 = FUN_1000835f0(puVar2,*(undefined8 *)(lVar10 + 0x30));
    lVar11 = FUN_1000835f0(puVar2,uVar7);
    if (lVar10 != lVar11) {
      if ((((*(byte *)(puVar2[2] + 8) & 0x20) != 0) && ((*(byte *)(lVar9 + 0x2c) & 0x18) != 8)) &&
         (lVar9 = FUN_10013ab00(puVar2 + 0xa7,uVar14), (*(byte *)(lVar9 + 0x2c) & 0x18) != 8)) {
        if (param_2 < uVar14) {
          uVar16 = param_2;
          uVar13 = uVar14;
        }
        else {
          puVar12 = (ulonglong *)FUN_10013b240(puVar2 + 0xa7,uVar14);
          if ((puVar12 != (ulonglong *)0x0) &&
             (((param_2 < *puVar12 || (puVar12[1] <= param_2)) ||
              (lVar9 = get_segm_base(puVar12), 0xf < param_2 - lVar9)))) goto code_r0x0001000b0bf7;
          uVar16 = FUN_10006dd90(puVar2,param_2);
          uVar13 = param_2;
        }
        cVar4 = FUN_10020d610(puVar2,uVar13,uVar16,0xffffffff);
        if (cVar4 != '\0') {
          lVar9 = FUN_10013ab00(puVar2 + 0xa7,param_2);
          goto code_r0x0001000b08c1;
        }
      }
code_r0x0001000b0bf7:
      FUN_10011d090(puVar2,9,uVar14,0);
      goto code_r0x0001000b0c09;
    }
  }
code_r0x0001000b08c1:
  uVar16 = FUN_10006d8f0(puVar2,param_2,4);
  uVar15 = (uint)uVar16;
  if (((uVar15 & 0x600) == 0x600) ||
     ((*(char *)(lVar9 + 0xb8) == '\x01' && (cVar4 = FUN_100070960(puVar2,param_2), cVar4 == '\0')))
     ) {
code_r0x0001000b0a21:
    uStack_1f8 = 0xffffffffffffffff;
    uStack_1f0 = 0;
    if (param_4 != 0x15) {
      uStack_208 = (char)param_4;
      FUN_1000ad540(puVar2,uVar14,param_2,0);
      if (param_4 - 0x10 < 2) goto code_r0x0001000b0976;
      uVar7 = 0;
      goto code_r0x0001000b0979;
    }
    if ((((uVar16 >> 0x1c & 1) != 0 && (uVar15 & 0x600) == 0x600) &&
        (cVar4 = FUN_1000b2c10(puVar2,&uStack_1f8,param_2), cVar4 == '\0')) &&
       (cVar4 = FUN_1000ad020(puVar2,&uStack_1f8,param_2), cVar4 == '\0')) {
      func_0x000100048a90(auStack_1c8);
      iVar5 = decode_insn(auStack_1c8,param_2);
      if (0 < iVar5) {
        cVar4 = FUN_100091170(puVar2,auStack_1c8,2);
        if (cVar4 == '\0') {
          lVar9 = FUN_10021b5c0(puVar2,param_2);
          if ((lVar9 != 0) && ((*(byte *)(lVar9 + 0x10) & 4) != 0)) {
            FUN_10008e4d0(alStack_1e0,param_2,0);
            iVar5 = FUN_10004bce0(0x47,param_2,alStack_1e0[0]);
            if (alStack_1e0[0] != 0) {
              alStack_1e0[1] = 0;
              func_0x0001003afc60();
            }
            if ((((iVar5 < 0) &&
                 ((lVar9 = FUN_10004bce0(0x24,auStack_1c8,0), lVar9 < 100 ||
                  (cVar4 = FUN_1002aa620(*puVar2,param_2,0x3a), cVar4 != '\0')))) &&
                (cVar4 = is_public_name(param_2), cVar4 == '\0')) &&
               (cVar4 = FUN_100218ac0(puVar2,param_2), cVar4 != '\0')) goto code_r0x0001000b0b8e;
          }
        }
        else {
          cVar4 = FUN_100218ac0();
          if ((cVar4 != '\0') && ((uVar15 & 0xc000) == 0xc000)) {
code_r0x0001000b0b8e:
            FUN_100094aa0(puVar2,param_2,&UNK_10198f3cf,0x100);
          }
        }
      }
    }
    uVar14 = FUN_10006dd90(puVar2,uVar14);
    if (param_2 != uVar14) goto code_r0x0001000b0c09;
    FUN_100077350(puVar2,param_2,0x10000);
  }
  else {
    uVar19 = *(ushort *)(lVar9 + 0x2c) & 0x18;
    lVar10 = getseg(uVar14);
    if ((lVar10 == 0) || ((*(byte *)(lVar10 + 0x2c) & 0x18) != 8)) {
      bVar18 = false;
    }
    else {
      bVar18 = true;
    }
    if (bVar18 != (uVar19 == 8)) goto code_r0x0001000b0a21;
    if (uVar19 != 8) {
code_r0x0001000b09bd:
      if (((*(char *)(lVar9 + 0xb8) != '\x03') ||
          (uVar13 = FUN_1001da070(*puVar2,10), (uVar13 & 8) == 0)) ||
         (lVar10 = FUN_10013ab00(puVar2 + 0xa7,uVar14), lVar10 == lVar9)) {
        iVar5 = func_0x0001000eec40(puVar2);
        if ((iVar5 == 0x19) && (1 < param_4 - 0x10)) {
          FUN_1000f0740(*puVar2,param_2);
        }
        else {
          auto_mark_range(param_2,param_2 + 1,0x14);
        }
      }
      goto code_r0x0001000b0a21;
    }
    if (param_4 == 0x11) goto code_r0x0001000b0a21;
    if (param_4 != 0x10) goto code_r0x0001000b09bd;
    uStack_1f8 = 0xffffffffffffffff;
    uStack_1f0 = 0;
    uStack_208 = (char)param_4;
    FUN_1000ad540(puVar2,uVar14,param_2,0);
code_r0x0001000b0976:
    uVar7 = 1;
code_r0x0001000b0979:
    FUN_1000ecf70(puVar2,uVar14,param_2,uVar7);
    FUN_1000acd70(puVar2,param_2);
    FUN_1000ac7a0(puVar2,param_2,uVar14);
  }
  if (pcRam0000000101fddab8 != (code *)0x0) {
    (*pcRam0000000101fddab8)(param_2,1);
  }
code_r0x0001000b0c09:
  FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_228);
  return;
}

