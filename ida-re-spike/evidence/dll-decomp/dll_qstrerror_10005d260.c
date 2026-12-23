// requested: qstrerror
// resolved: qstrerror @ 10005d260


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined * qstrerror(int param_1)

{
  ulonglong uVar1;
  longlong *plVar2;
  undefined4 uVar3;
  int iVar4;
  undefined8 *puVar5;
  longlong lVar6;
  undefined8 uVar7;
  undefined8 uVar8;
  undefined8 uVar9;
  undefined8 uVar10;
  undefined4 *puVar11;
  longlong lVar12;
  longlong lVar13;
  undefined *puVar14;
  longlong unaff_GS_OFFSET;
  undefined1 auStack_438 [32];
  undefined1 auStack_418 [984];
  undefined *puStack_40;
  ulonglong uStack_18;
  undefined8 uStack_10;
  
                    /* 0x5d260  1433  qstrerror */
  if (param_1 == -1) {
    puStack_40 = &UNK_10005d272;
    param_1 = get_qerrno();
  }
  if (param_1 == 0) {
    return &UNK_101992300;
  }
  if (param_1 == 1) {
    uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_438;
    puVar11 = (undefined4 *)_errno();
    uVar3 = *puVar11;
    lVar6 = *(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8);
    plVar2 = (longlong *)(lVar6 + 0xc0);
    iVar4 = strerror_s(auStack_418,0x400,uVar3);
    if (iVar4 == 0) {
      lVar12 = func_0x0001015f0e20(auStack_418);
      if (lVar12 == 0) {
        *(undefined8 *)(lVar6 + 200) = 0;
      }
      else {
        uVar1 = lVar12 + 1;
        if (*(ulonglong *)(lVar6 + 0xd0) < uVar1) {
          lVar13 = qvector_reserve(plVar2,*plVar2,uVar1,1);
          *plVar2 = lVar13;
        }
        *(ulonglong *)(lVar6 + 200) = uVar1;
        func_0x0001015f0dc6(*plVar2,auStack_418,lVar12);
        *(undefined1 *)(lVar12 + *plVar2) = 0;
      }
    }
    else {
      FUN_10002cc20(plVar2,&UNK_1019c7f10,uVar3);
    }
    puVar14 = (undefined *)FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_438);
    return puVar14;
  }
  puStack_40 = &UNK_10005d2a8;
  puVar5 = (undefined8 *)func_0x0001003b3bf0();
  if (param_1 != -1) {
    puStack_40 = &UNK_10005d2bd;
    lVar6 = FUN_10005d190(0,param_1);
    if (lVar6 != 0) {
      puStack_40 = &UNK_10005d2d9;
      uVar7 = get_error_data(3);
      puStack_40 = &UNK_10005d2e6;
      uVar8 = get_error_data(2);
      puStack_40 = &UNK_10005d2f3;
      uVar9 = get_error_data(1);
      puStack_40 = &UNK_10005d2fd;
      uVar10 = get_error_data(0);
      puStack_40 = &UNK_10005d318;
      uStack_18 = uVar8;
      uStack_10 = uVar7;
      FUN_10005d220(puVar5,lVar6,uVar10,uVar9);
      return (undefined *)*puVar5;
    }
  }
  puStack_40 = &UNK_10005d347;
  FUN_10002cc20(puVar5,&UNK_101992310,param_1);
  return (undefined *)*puVar5;
}

