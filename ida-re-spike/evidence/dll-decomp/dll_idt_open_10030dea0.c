// requested: idt_open
// resolved: idt_open @ 10030dea0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void idt_open(longlong param_1,code *param_2)

{
  char cVar1;
  int iVar2;
  int iVar3;
  longlong lVar4;
  longlong lVar5;
  undefined *puVar6;
  undefined8 uVar7;
  longlong lVar8;
  undefined *puVar9;
  longlong *plVar10;
  undefined1 auStack_dc8 [32];
  longlong *plStack_da8;
  code *pcStack_da0;
  undefined **ppuStack_d98;
  longlong lStack_d88;
  undefined *puStack_d80;
  longlong lStack_d78;
  undefined8 uStack_d70;
  longlong lStack_d68;
  undefined *puStack_d60;
  longlong lStack_d58;
  undefined8 uStack_d50;
  undefined *puStack_d48;
  longlong lStack_d40;
  undefined8 uStack_d38;
  longlong lStack_d30;
  longlong lStack_d28;
  undefined8 uStack_d20;
  longlong *plStack_d18;
  longlong *plStack_d10;
  undefined *puStack_d08;
  undefined8 uStack_d00;
  undefined8 uStack_cf8;
  undefined8 uStack_cf0;
  undefined8 uStack_ce8;
  undefined8 uStack_ce0;
  undefined8 uStack_cd8;
  longlong lStack_cd0;
  undefined4 uStack_cc8;
  char cStack_cc4;
  undefined8 uStack_cc0;
  longlong *plStack_cb8;
  longlong lStack_cb0;
  undefined8 uStack_ca8;
  undefined8 uStack_ca0;
  longlong lStack_c98;
  undefined8 uStack_c90;
  undefined8 uStack_c88;
  uint uStack_c80;
  undefined1 *puStack_c78;
  undefined8 uStack_c70;
  undefined1 *puStack_c68;
  undefined1 *puStack_c60;
  undefined4 uStack_c58;
  undefined4 uStack_c50;
  undefined1 auStack_c4c [1024];
  undefined1 auStack_84c [1024];
  undefined1 auStack_44c [1028];
  ulonglong uStack_48;
  
                    /* 0x30dea0  936  idt_open */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_dc8;
  plVar10 = (longlong *)0x0;
  cVar1 = FUN_10030ae70(param_1,&lStack_d88);
  if (cVar1 == '\0') goto code_r0x00010030e49a;
  if (lStack_d88 != 0) {
    (*param_2)(param_1,0);
  }
  lVar8 = *(longlong *)(param_1 + 0x20);
  lVar4 = get_file_ext(lVar8);
  if (lVar4 == 0) goto code_r0x00010030e49a;
  iVar2 = _stricmp(lVar4,&UNK_1019bb71c);
  if (iVar2 == 0) {
    iVar2 = 2;
  }
  else {
    iVar2 = _stricmp(lVar4,&UNK_1019bc3c8);
    if (iVar2 != 0) goto code_r0x00010030e49a;
    iVar2 = 1;
  }
  lVar4 = func_0x0001015f0dd2(lVar8,0x21);
  iVar3 = -1;
  if (lVar4 != 0) {
    iVar3 = (int)lVar4 - (int)lVar8;
  }
  lStack_d30 = 0;
  lStack_d28 = 0;
  uStack_d20 = 0;
  if (iVar3 < 0) {
    uVar7 = fopenRB(lVar8);
    lStack_d68 = make_linput(uVar7);
code_r0x00010030e204:
    if (lStack_d68 != 0) {
      plStack_d18 = &lStack_d68;
      uStack_cc8 = 0;
      lStack_cb0 = 0;
      uStack_c88 = 0;
      uStack_ca8 = 0;
      uStack_ca0 = 0;
      lStack_c98 = 0;
      uStack_c90 = 0;
      uStack_d00 = 0;
      uStack_cf8 = 0;
      uStack_cf0 = 0;
      uStack_ce8 = 0;
      uStack_ce0 = 0;
      uStack_cd8 = 0;
      lStack_cd0 = lStack_d68;
      if (iVar2 == 2) {
        cStack_cc4 = '\x01';
        puStack_d08 = &UNK_1019bc430;
        uStack_cc0 = 0;
        plStack_cb8 = (longlong *)0x0;
        uStack_c80 = 0;
        uStack_c70 = 0;
        uStack_c58 = 0;
        uStack_c50 = 0;
        puStack_c78 = auStack_c4c;
        puStack_c68 = auStack_84c;
        puStack_c60 = auStack_44c;
        iVar2 = FUN_10030b720(&puStack_d08);
        if (iVar2 == 0) {
          (*param_2)(param_1,1,&puStack_d08);
          if (lStack_c98 != 0) {
            uStack_c90 = 0;
            func_0x0001003afc60();
            lStack_c98 = 0;
            uStack_c88 = 0;
          }
          if (lStack_cb0 != 0) {
            uStack_ca8 = 0;
            func_0x0001003afc60();
            lStack_cb0 = 0;
            uStack_ca0 = 0;
          }
          goto code_r0x00010030e43c;
        }
        if (lStack_c98 != 0) {
          uStack_c90 = 0;
          func_0x0001003afc60();
          lStack_c98 = 0;
          uStack_c88 = 0;
        }
        if (lStack_cb0 != 0) {
          uStack_ca8 = 0;
          func_0x0001003afc60();
          lStack_cb0 = 0;
          uStack_ca0 = 0;
        }
        puStack_d08 = &UNK_1019bc3d0;
        if (cStack_cc4 != '\0') {
          func_0x0001003afc60(uStack_cf8);
          func_0x0001003afc60(uStack_ce8);
          func_0x0001003afc60(uStack_ce0);
        }
      }
      else {
        puStack_d08 = &UNK_1019bc408;
        uStack_cc0 = 0x100000000;
        uStack_c80 = uStack_c80 & 0xffffff00;
        cStack_cc4 = '\0';
        plStack_cb8 = plVar10;
        iVar2 = FUN_10030b910(&puStack_d08);
        if (iVar2 == 0) {
          (*param_2)(param_1,1,&puStack_d08);
          if (lStack_c98 != 0) {
            uStack_c90 = 0;
            func_0x0001003afc60();
            lStack_c98 = 0;
            uStack_c88 = 0;
          }
          if (lStack_cb0 != 0) {
            uStack_ca8 = 0;
            func_0x0001003afc60();
            lStack_cb0 = 0;
            uStack_ca0 = 0;
          }
code_r0x00010030e43c:
          puStack_d08 = &UNK_1019bc3d0;
          if (cStack_cc4 != '\0') {
            func_0x0001003afc60(uStack_cf8);
            func_0x0001003afc60(uStack_ce8);
            func_0x0001003afc60(uStack_ce0);
          }
        }
        else {
          if (lStack_c98 != 0) {
            uStack_c90 = 0;
            func_0x0001003afc60();
            lStack_c98 = 0;
            uStack_c88 = 0;
          }
          if (lStack_cb0 != 0) {
            uStack_ca8 = 0;
            func_0x0001003afc60();
            lStack_cb0 = 0;
            uStack_ca0 = 0;
          }
          puStack_d08 = &UNK_1019bc3d0;
          if (cStack_cc4 != '\0') {
            func_0x0001003afc60(uStack_cf8);
            func_0x0001003afc60(uStack_ce8);
            func_0x0001003afc60(uStack_ce0);
          }
        }
      }
      close_linput(lStack_d68);
    }
  }
  else {
    lVar4 = (longlong)iVar3;
    puStack_d60 = (undefined *)0x0;
    lStack_d58 = 0;
    uStack_d50 = 0;
    if (iVar3 != 0) {
      lVar5 = lVar4 + 1;
      if (lVar5 != 0) {
        puStack_d60 = (undefined *)qvector_reserve(&puStack_d60,0,lVar5,1);
      }
      lStack_d58 = lVar5;
      func_0x0001015f0dc6(puStack_d60,lVar8,lVar4);
      puStack_d60[lVar4] = 0;
    }
    puStack_d80 = (undefined *)0x0;
    lStack_d78 = 0;
    uStack_d70 = 0;
    lVar8 = lVar4 + 1 + lVar8;
    if (lVar8 != 0) {
      lVar5 = func_0x0001015f0e20(lVar8);
      lVar4 = lVar5 + 1;
      puVar6 = (undefined *)0x0;
      if (lVar4 != 0) {
        puVar6 = (undefined *)qvector_reserve(&puStack_d80,0,lVar4,1);
        puStack_d80 = puVar6;
      }
      lStack_d78 = lVar4;
      func_0x0001015f0dc6(puVar6,lVar8,lVar5);
      puStack_d80[lVar5] = 0;
    }
    puVar6 = &UNK_10198c24b;
    if (lStack_d58 != 0) {
      puVar6 = puStack_d60;
    }
    lStack_d88 = open_linput(puVar6,0);
    if (lStack_d88 != 0) {
      plStack_d10 = &lStack_d88;
      puStack_d48 = (undefined *)0x0;
      lStack_d40 = 0;
      uStack_d38 = 0;
      puVar6 = &UNK_10198c24b;
      if (lStack_d78 != 0) {
        puVar6 = puStack_d80;
      }
      ppuStack_d98 = &puStack_d48;
      pcStack_da0 = FUN_10030d870;
      plStack_da8 = &lStack_d30;
      iVar3 = zip_extract_archive_entry(lStack_d88,puVar6,0,0);
      if (iVar3 == 0) {
        plStack_d18 = (longlong *)FUN_1015ef998(0x20);
        if (plStack_d18 == (longlong *)0x0) {
          plVar10 = (longlong *)0x0;
        }
        else {
          *plStack_d18 = (longlong)&UNK_1019bc3f8;
          plStack_d18[3] = (longlong)&lStack_d30;
          *(undefined4 *)(plStack_d18 + 2) = 0x400;
          plStack_d18[1] = lStack_d28;
          plVar10 = plStack_d18;
        }
        lStack_d68 = create_generic_linput(plVar10);
        if (puStack_d48 != (undefined *)0x0) {
          lStack_d40 = 0;
          func_0x0001003afc60();
          puStack_d48 = (undefined *)0x0;
          uStack_d38 = 0;
        }
        close_linput(lStack_d88);
        if (puStack_d80 != (undefined *)0x0) {
          lStack_d78 = 0;
          func_0x0001003afc60();
          puStack_d80 = (undefined *)0x0;
          uStack_d70 = 0;
        }
        if (puStack_d60 != (undefined *)0x0) {
          lStack_d58 = 0;
          func_0x0001003afc60();
        }
        goto code_r0x00010030e204;
      }
      puVar6 = &UNK_10198c24b;
      if (lStack_d40 != 0) {
        puVar6 = puStack_d48;
      }
      puVar9 = &UNK_10198c24b;
      if (lStack_d58 != 0) {
        puVar9 = puStack_d60;
      }
      FUN_10004bc80(&UNK_1019986e8,puVar9,puVar6);
      if (puStack_d48 != (undefined *)0x0) {
        lStack_d40 = 0;
        func_0x0001003afc60();
        puStack_d48 = (undefined *)0x0;
        uStack_d38 = 0;
      }
      close_linput(lStack_d88);
    }
    if (puStack_d80 != (undefined *)0x0) {
      lStack_d78 = 0;
      func_0x0001003afc60();
      puStack_d80 = (undefined *)0x0;
      uStack_d70 = 0;
    }
    if (puStack_d60 != (undefined *)0x0) {
      lStack_d58 = 0;
      func_0x0001003afc60();
    }
  }
  if (lStack_d30 != 0) {
    lStack_d28 = 0;
    func_0x0001003afc60();
  }
code_r0x00010030e49a:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_dc8);
  return;
}

