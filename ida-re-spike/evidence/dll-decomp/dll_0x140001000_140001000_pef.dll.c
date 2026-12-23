// requested: 0x140001000
// resolved: FUN_140001000 @ 140001000


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001000(undefined8 param_1)

{
  char cVar1;
  int iVar2;
  uint uVar3;
  longlong lVar4;
  longlong lVar5;
  undefined *puVar6;
  longlong lVar7;
  ulonglong uVar8;
  undefined1 *puVar9;
  int iVar10;
  undefined1 auStack_4c8 [32];
  undefined *puStack_4a8;
  undefined4 uStack_4a0;
  undefined1 uStack_498;
  undefined7 uStack_497;
  undefined1 uStack_490;
  undefined1 uStack_48f;
  undefined2 uStack_48e;
  undefined4 uStack_48c;
  undefined8 uStack_488;
  longlong lStack_480;
  ulonglong uStack_478;
  undefined8 uStack_470;
  undefined1 auStack_468 [8];
  undefined1 auStack_460 [4];
  uint uStack_45c;
  uint uStack_458;
  uint uStack_454;
  uint uStack_450;
  uint uStack_44c;
  ushort uStack_448;
  ushort uStack_446;
  uint uStack_444;
  undefined1 auStack_438 [1023];
  undefined1 uStack_39;
  ulonglong uStack_38;
  
  uStack_38 = _DAT_140007040 ^ (ulonglong)auStack_4c8;
  uRam00000001400070c0 = 0xffffffffffffffff;
  func_0x000140003741(0x140007030,&UNK_1400054b8,0,1);
  func_0x0001400037ef(param_1,0,0);
  func_0x0001400037e3(param_1,auStack_468,0x28);
  uStack_45c = uStack_45c >> 0x18 | (uStack_45c & 0xff0000) >> 8 | (uStack_45c & 0xff00) << 8 |
               uStack_45c << 0x18;
  uStack_458 = uStack_458 >> 0x18 | (uStack_458 & 0xff0000) >> 8 | (uStack_458 & 0xff00) << 8 |
               uStack_458 << 0x18;
  uStack_454 = uStack_454 >> 0x18 | (uStack_454 & 0xff0000) >> 8 | (uStack_454 & 0xff00) << 8 |
               uStack_454 << 0x18;
  uStack_450 = uStack_450 >> 0x18 | (uStack_450 & 0xff0000) >> 8 | (uStack_450 & 0xff00) << 8 |
               uStack_450 << 0x18;
  uStack_44c = uStack_44c >> 0x18 | (uStack_44c & 0xff0000) >> 8 | (uStack_44c & 0xff00) << 8 |
               uStack_44c << 0x18;
  uStack_444 = uStack_444 >> 0x18 | (uStack_444 & 0xff0000) >> 8 | (uStack_444 & 0xff00) << 8 |
               uStack_444 << 0x18;
  uStack_448 = uStack_448 >> 8 | uStack_448 << 8;
  uStack_446 = uStack_446 >> 8 | uStack_446 << 8;
  iVar2 = strncmp(auStack_460,&UNK_140005300,4);
  if (iVar2 == 0) {
    puVar6 = &UNK_140005308;
  }
  else {
    iVar2 = strncmp(auStack_460,&UNK_14000530c,4);
    if (iVar2 != 0) goto code_r0x00014000114d;
    puVar6 = &UNK_140005314;
  }
  func_0x000140003795(puVar6,1);
  lVar4 = func_0x00014000378f();
  if (*(int *)(lVar4 + 4) == 0xf) {
    uStack_497 = 0;
    uStack_490 = 0;
    uStack_48f = 0;
    uStack_48c = 0;
    uStack_498 = 0;
    func_0x0001400037f5(&uStack_498,4,&UNK_1400054c0);
  }
code_r0x00014000114d:
  func_0x000140003735(3,4,0);
  func_0x000140003735(3,2,1);
  lStack_480 = 0;
  uStack_478 = 0;
  uStack_470 = 0;
  if (uStack_448 != 0) {
    uVar3 = (uint)uStack_448;
    if (uStack_448 != 0) {
      lStack_480 = func_0x00014000371d(&lStack_480,0,uVar3,0x1c);
      func_0x0001400046d8(uStack_478 * 0x1c + lStack_480,0,(uVar3 - uStack_478) * 0x1c);
      uStack_478 = (ulonglong)uVar3;
    }
    func_0x0001400037e3(param_1,lStack_480,uStack_478 * 0x1c);
  }
  lVar4 = 0;
  uStack_498 = 0;
  uStack_497 = 0;
  iVar2 = 0;
  if (uStack_478 != 0) {
    uVar8 = 0;
    lVar7 = 0;
    do {
      uVar3 = *(uint *)(lVar7 + lStack_480);
      *(uint *)(lVar7 + lStack_480) =
           uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18;
      uVar3 = *(uint *)(lVar7 + 4 + lStack_480);
      *(uint *)(lVar7 + 4 + lStack_480) =
           uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18;
      uVar3 = *(uint *)(lVar7 + 8 + lStack_480);
      *(uint *)(lVar7 + 8 + lStack_480) =
           uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18;
      uVar3 = *(uint *)(lVar7 + 0xc + lStack_480);
      *(uint *)(lVar7 + 0xc + lStack_480) =
           uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18;
      uVar3 = *(uint *)(lVar7 + 0x10 + lStack_480);
      *(uint *)(lVar7 + 0x10 + lStack_480) =
           uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18;
      uVar3 = *(uint *)(lVar7 + 0x14 + lStack_480);
      *(uint *)(lVar7 + 0x14 + lStack_480) =
           uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18;
      if (*(char *)(lVar7 + 0x18 + lStack_480) == '\x04') {
        lVar4 = uVar8 * 0x1c + lStack_480;
      }
      iVar2 = iVar2 + 1;
      lVar7 = lVar7 + 0x1c;
      uVar8 = (ulonglong)iVar2;
    } while (uVar8 < uStack_478);
    uStack_498 = (undefined1)lVar4;
    uStack_497 = (undefined7)((ulonglong)lVar4 >> 8);
  }
  iVar2 = (int)uStack_478;
  iVar10 = 0;
  lVar7 = lStack_480;
  if (uStack_478 != 0) {
    uVar8 = 0;
    lVar4 = 0;
    do {
      if (*(int *)(lVar4 + lVar7) == -1) {
        auStack_438[0] = 0;
        puVar9 = (undefined1 *)0x0;
      }
      else {
        func_0x0001400037ef(param_1,(longlong)*(int *)(lVar4 + lVar7) +
                                    (longlong)(iVar2 * 0x1c + 0x28),0);
        func_0x0001400037e3(param_1,auStack_438,0x400);
        uStack_39 = 0;
        puVar9 = auStack_438;
        lVar7 = lStack_480;
      }
      switch(*(undefined1 *)(lVar4 + 0x18 + lVar7)) {
      case 0:
      case 6:
        puStack_4a8 = &UNK_1400054cc;
        goto code_r0x000140001330;
      case 1:
        puStack_4a8 = &UNK_1400054d4;
        if (*(int *)(lVar4 + 0xc + lVar7) != 0) {
          puStack_4a8 = &UNK_1400054c4;
        }
        uStack_4a0 = 0;
        break;
      case 2:
        puStack_4a8 = &UNK_1400054c4;
        uStack_4a0 = 1;
        break;
      case 3:
        puStack_4a8 = &UNK_1400054d8;
code_r0x000140001330:
        uStack_4a0 = 0;
        break;
      case 4:
      case 5:
      case 7:
      case 8:
        goto code_r0x0001400013dd;
      default:
        FUN_140001680(&UNK_1400054e0,lVar7,&IMAGE_DOS_HEADER_140000000,puVar9);
        goto code_r0x0001400013d1;
      }
      FUN_140001f30(iVar10,param_1,uVar8 * 0x1c + lVar7);
      if (iVar10 == 0) {
        func_0x0001400037ad();
      }
      cVar1 = *(char *)(lVar4 + 0x19 + lStack_480);
      if (cVar1 == '\x01') {
        puVar6 = &UNK_140005330;
      }
      else if (cVar1 == '\x04') {
        puVar6 = &UNK_140005348;
      }
      else if (cVar1 == '\x05') {
        puVar6 = &UNK_140005368;
      }
      else {
        func_0x000140003717(auStack_438,0x400,&UNK_140005398);
        puVar6 = auStack_438;
      }
      FUN_140001650(*(undefined4 *)(lVar4 + 4 + lStack_480),1,&UNK_1400054f8,puVar6);
code_r0x0001400013d1:
      lVar7 = lStack_480;
code_r0x0001400013dd:
      iVar10 = iVar10 + 1;
      lVar4 = lVar4 + 0x1c;
      uVar8 = (ulonglong)iVar10;
    } while (uVar8 < uStack_478);
    lVar4 = CONCAT71(uStack_497,uStack_498);
  }
  if (lVar4 != 0) {
    uStack_498 = 0;
    uStack_497 = 0;
    uStack_490 = 0;
    uStack_48f = 0;
    uStack_48e = 0;
    uStack_48c = 0;
    uStack_488 = 0;
    uVar3 = *(uint *)(lVar4 + 0x10);
    if (uVar3 != 0) {
      lVar5 = func_0x00014000371d(&uStack_498,0,uVar3,1);
      uStack_498 = (undefined1)lVar5;
      uStack_497 = (undefined7)((ulonglong)lVar5 >> 8);
      lVar7 = CONCAT44(uStack_48c,CONCAT22(uStack_48e,CONCAT11(uStack_48f,uStack_490)));
      func_0x0001400046d8(lVar7 + lVar5,0,(ulonglong)uVar3 - lVar7);
      uStack_490 = (undefined1)uVar3;
      uStack_48f = (undefined1)(uVar3 >> 8);
      uStack_48e = (undefined2)(uVar3 >> 0x10);
    }
    uStack_48c = 0;
    func_0x0001400037ef(param_1,*(undefined4 *)(lVar4 + 0x14),0);
    func_0x0001400037e3(param_1,CONCAT71(uStack_497,uStack_498),
                        CONCAT44(uStack_48c,CONCAT22(uStack_48e,CONCAT11(uStack_48f,uStack_490))));
    FUN_140002180(&uStack_498,&lStack_480);
    if (CONCAT71(uStack_497,uStack_498) != 0) {
      uStack_490 = 0;
      uStack_48f = 0;
      uStack_48e = 0;
      uStack_48c = 0;
      func_0x000140003711();
    }
    lVar7 = lStack_480;
  }
  if (lVar7 != 0) {
    uStack_478 = 0;
    func_0x000140003711(lVar7);
  }
  FUN_140003910(uStack_38 ^ (ulonglong)auStack_4c8);
  return;
}

