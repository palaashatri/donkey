// requested: determine_rtl
// resolved: determine_rtl @ 100229ac0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void determine_rtl(void)

{
  longlong *plVar1;
  undefined8 *puVar2;
  longlong *plVar3;
  char cVar4;
  undefined4 uVar5;
  int iVar6;
  undefined8 uVar7;
  longlong lVar8;
  undefined *puVar9;
  undefined *puVar10;
  undefined1 auStack_468 [32];
  longlong lStack_448;
  undefined8 uStack_440;
  undefined *puStack_438;
  longlong lStack_430;
  undefined8 uStack_428;
  undefined1 auStack_418 [1024];
  ulonglong uStack_18;
  
                    /* 0x229ac0  333  determine_rtl */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_468;
  puVar10 = &UNK_1019ae530;
  uVar5 = FUN_1001da070(*puVar2,5);
  switch(uVar5) {
  case 4:
    puVar10 = &UNK_1019a5278;
    break;
  case 7:
    puVar10 = &UNK_1019a5290;
    break;
  case 8:
    puVar10 = &UNK_1019a5294;
    break;
  case 9:
    puVar10 = &UNK_1019a5298;
    break;
  case 10:
    puVar10 = &UNK_1019a529c;
    break;
  case 0xb:
    cVar4 = FUN_1001da1c0(*puVar2,3,4);
    puVar10 = &UNK_1019a52a4;
    if (cVar4 != '\0') {
      puVar10 = &UNK_1019ae53c;
    }
    break;
  case 0xc:
  case 0xe:
  case 0xf:
  case 0x10:
    goto code_r0x00010022738a;
  case 0x11:
    get_loader_name(auStack_418,0x400);
    puVar10 = auStack_418;
    break;
  case 0x12:
    cVar4 = FUN_1001da1c0(*puVar2,3,4);
    puVar10 = &UNK_1019a52d8;
    if (cVar4 != '\0') {
      puVar10 = &UNK_1019ae544;
    }
    break;
  case 0x16:
  case 0x17:
    puVar10 = &UNK_1019ae538;
    break;
  case 0x19:
    cVar4 = FUN_1001da1c0(*puVar2,3,4);
    puVar10 = &UNK_1019a5324;
    if (cVar4 != '\0') {
      puVar10 = &UNK_1019ae550;
    }
  }
  lStack_448 = 0;
  uStack_440 = 0;
  lStack_448 = FUN_1015ef998(0x28);
  *(longlong *)lStack_448 = lStack_448;
  *(longlong *)(lStack_448 + 8) = lStack_448;
  *(longlong *)(lStack_448 + 0x10) = lStack_448;
  *(undefined2 *)(lStack_448 + 0x18) = 0x101;
  uVar7 = FUN_1001da070(*puVar2,0x10);
  cVar4 = FUN_100226190(puVar2,uVar7,puVar10,&lStack_448);
  if (cVar4 == '\0') {
    if (*(int *)(puVar2[2] + 4) == 0x20) {
      FUN_100228050(puVar2,&UNK_1019ae560);
    }
  }
  else {
    puStack_438 = (undefined *)0x0;
    lStack_430 = 0;
    uStack_428 = 0;
    uVar7 = FUN_1001da070(*puVar2,0x10);
    lVar8 = get_ea_name(&puStack_438,uVar7,0x200,0);
    puVar10 = puStack_438;
    if (0 < lVar8) {
      puVar9 = &UNK_10198c24b;
      if (lStack_430 != 0) {
        puVar9 = puStack_438;
      }
      iVar6 = func_0x0001015f0e32(puVar9,&UNK_1019ae558);
      if (iVar6 == 0) {
        uVar7 = FUN_1001da070(*puVar2,0x10);
        clr_abits(uVar7,0x400);
        puVar10 = puStack_438;
      }
    }
    if (puVar10 != (undefined *)0x0) {
      lStack_430 = 0;
      func_0x0001003afc60(puVar10);
    }
  }
  cVar4 = *(char *)((longlong)*(longlong **)(lStack_448 + 8) + 0x19);
  plVar3 = *(longlong **)(lStack_448 + 8);
  while (cVar4 == '\0') {
    FUN_100061000(&lStack_448,&lStack_448,plVar3[2]);
    plVar1 = (longlong *)*plVar3;
    func_0x0001015ef9d4(plVar3,0x28);
    plVar3 = plVar1;
    cVar4 = *(char *)((longlong)plVar1 + 0x19);
  }
  func_0x0001015ef9d4(lStack_448,0x28);
code_r0x00010022738a:
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_468);
  return;
}

