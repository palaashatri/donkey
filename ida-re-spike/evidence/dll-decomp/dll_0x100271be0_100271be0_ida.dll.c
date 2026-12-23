// requested: 0x100271be0
// resolved: set_compiler @ 100271be0


undefined8 set_compiler(byte *param_1,ulonglong param_2,longlong param_3)

{
  ulonglong uVar1;
  undefined1 (*pauVar2) [16];
  longlong *plVar3;
  longlong lVar4;
  byte bVar5;
  char cVar6;
  undefined1 uVar7;
  int iVar8;
  uint uVar9;
  int iVar10;
  ulonglong uVar11;
  undefined8 uVar12;
  longlong lVar13;
  byte bVar14;
  undefined *puVar15;
  ulonglong uVar16;
  bool bVar17;
  undefined1 auStack_58 [16];
  undefined *puStack_48;
  ulonglong uStack_40;
  ulonglong uStack_38;
  
                    /* 0x271be0  1609  set_compiler */
  lVar4 = lRam0000000101fddb40;
  uVar11 = getinf(0x43);
  if (((uVar11 & 0x40) == 0) || ((param_2 & 8) != 0)) {
    pauVar2 = (undefined1 (*) [16])(lVar4 + 0x360);
    auStack_58 = *pauVar2;
    bVar5 = auStack_58[1] & 0xf0;
    if (bVar5 == 0xc0) {
      uVar11 = auStack_58._8_8_ >> 0x20;
    }
    else {
      uVar11 = (ulonglong)bVar5;
    }
    bVar17 = false;
    uVar16 = uVar11;
    if ((param_2 & 4) == 0) {
      bVar5 = *param_1;
      bVar14 = (*pauVar2)[0] & 0xf;
      if ((bVar14 != 0) &&
         (((bVar5 & 0xf) == 0 || ((*(char *)(lVar4 + 0x362) != '\0' && ((param_2 & 1) == 0))))))
      goto code_r0x000100271c9c;
      bVar17 = (bVar5 & 0xf) != bVar14;
      if ((param_2 & 2) == 0) {
        bVar5 = getinf(0x3a);
        uVar12 = *(undefined8 *)(param_1 + 8);
        *(undefined8 *)*pauVar2 = *(undefined8 *)param_1;
        *(undefined8 *)(lVar4 + 0x368) = uVar12;
        if (*(char *)(lVar4 + 0x369) == '\0') {
          uVar7 = calc_default_sizeof_ldbl(*param_1);
          *(undefined1 *)(lVar4 + 0x369) = uVar7;
        }
        if ((param_2 & 1) == 0) {
          *(byte *)(lVar4 + 0x361) =
               *(byte *)(lVar4 + 0x361) ^ (*(byte *)(lVar4 + 0x361) ^ bVar5) & 0xc;
        }
        if ((param_1[1] & 0xf0) == 0xc0) {
          uVar16 = (ulonglong)*(uint *)(param_1 + 0xc);
        }
        else {
          uVar16 = (ulonglong)(param_1[1] & 0xf0);
        }
      }
      else {
        if (bVar5 == 0) goto code_r0x000100271c9c;
        (*pauVar2)[0] = bVar5;
        plVar3 = *(longlong **)(lVar4 + 0x668);
        lVar13 = *plVar3;
        *(undefined1 *)(lVar13 + 0x363) = 1;
        *(undefined4 *)(lVar13 + 0x365) = 0x8040200;
        cVar6 = FUN_1001da1c0(*plVar3,3,4);
        if (cVar6 == '\0') {
          cVar6 = FUN_1001da1c0(*plVar3,3,2);
          if ((cVar6 == '\0') || ((*(byte *)(*plVar3 + 0x38c) & 0x80) != 0)) {
            *(undefined1 *)(lVar13 + 0x362) = 2;
            *(undefined1 *)(lVar13 + 0x365) = 2;
            bVar5 = 2;
          }
          else {
            *(undefined1 *)(lVar13 + 0x362) = 4;
            bVar5 = 3;
          }
        }
        else {
          *(undefined1 *)(lVar13 + 0x362) = 4;
          bVar5 = FUN_1001da070(*plVar3,0x39);
          uVar7 = 4;
          if ((bVar5 & 0xf) == 6) {
            uVar7 = 8;
          }
          *(undefined1 *)(lVar13 + 0x367) = uVar7;
          bVar5 = 1;
        }
        *(undefined1 *)(lVar13 + 0x364) = *(undefined1 *)(lVar13 + 0x362);
        *(byte *)(lVar13 + 0x361) = *(byte *)(lVar13 + 0x361) & 0xfc;
        *(byte *)(lVar13 + 0x361) = *(byte *)(lVar13 + 0x361) | bVar5;
        uVar7 = calc_default_sizeof_ldbl(*(undefined1 *)(lVar13 + 0x360));
        *(undefined1 *)(lVar13 + 0x369) = uVar7;
      }
      cVar6 = must_journal();
      if (cVar6 != '\0') {
        func_0x0001001daaa0(auStack_58,pauVar2);
      }
    }
    iVar10 = (int)uVar16;
    puStack_48 = (undefined *)0x0;
    uStack_40 = 0;
    uStack_38 = 0;
    get_abi_name(&puStack_48);
    if (param_3 != 0) {
      puVar15 = &UNK_10198c24b;
      if (uStack_40 != 0) {
        puVar15 = puStack_48;
      }
      iVar8 = func_0x0001015f0e32(puVar15,param_3);
      if (iVar8 != 0) {
        FUN_1001deac0(lVar4,0x51,param_3,0);
        func_0x0001002808b0(lVar4,param_3);
        lVar13 = func_0x0001015f0e20(param_3);
        if (lVar13 == 0) {
          uStack_40 = 0;
        }
        else {
          uVar1 = lVar13 + 1;
          if (uStack_38 < uVar1) {
            puStack_48 = (undefined *)qvector_reserve(&puStack_48,puStack_48,uVar1,1);
          }
          uStack_40 = uVar1;
          func_0x0001015f0dc6(puStack_48,param_3,lVar13);
          puStack_48[lVar13] = 0;
        }
      }
    }
    iVar8 = iVar10;
    if ((uVar16 & 0xffffffef) == 0) {
      iVar8 = FUN_10026dd50(*(undefined8 *)(lVar4 + 0x668),uVar11);
    }
    setinf(99,iVar8);
    FUN_10027d730(lVar4,5,0,0,0);
    setinf(0x43,0);
    uVar9 = get_merge_state();
    FUN_10006c370(0xb,~(uVar9 >> 1) & 1);
    if (bVar17) {
      FUN_10029fd30(lVar4,1);
    }
    if ((param_2 & 8) != 0) {
      uVar9 = getinf(0x43);
      setinf(0x43,uVar9 | 0x40);
    }
    if ((((iVar10 == 0xb0) || (iVar10 == 0x100)) && ((int)uVar11 != 0xb0)) && ((int)uVar11 != 0x100)
       ) {
      iVar10 = add_encoding(&UNK_1019a4cf0);
      iVar8 = get_default_encoding_idx(1);
      if (iVar8 != iVar10) {
        FUN_10004bc80(&UNK_1019b31f8);
        set_default_encoding_idx(1,iVar10);
      }
    }
    if (puStack_48 != (undefined *)0x0) {
      uStack_40 = 0;
      qfree();
    }
    uVar12 = 1;
  }
  else {
code_r0x000100271c9c:
    uVar12 = 0;
  }
  return uVar12;
}

