// requested: 0x1400010b0
// resolved: FUN_1400010b0 @ 1400010b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_1400010b0(undefined8 param_1)

{
  code *pcVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  uint uVar7;
  ulonglong uVar8;
  undefined1 auStack_d8 [32];
  undefined *puStack_b8;
  undefined *puStack_b0;
  int iStack_a8;
  int iStack_a4;
  uint uStack_9c;
  uint uStack_94;
  uint uStack_90;
  uint uStack_8c;
  uint uStack_88;
  uint uStack_80;
  uint uStack_78;
  uint uStack_74;
  ulonglong uStack_28;
  
  uStack_28 = _DAT_140006080 ^ (ulonglong)auStack_d8;
  func_0x0001400021c6(3,4,0);
  func_0x0001400021c6(3,2,1);
  func_0x0001400021fc(&UNK_140004350,1);
  func_0x000140002226(param_1,&iStack_a8,0x80);
  iVar2 = FUN_140001800(&iStack_a8);
  func_0x0001400021c6(3,0x20,iVar2 != 1);
  if ((uStack_78 & 0xff) != 0x20) {
    if ((uStack_78 & 0xff) != 0) {
      FUN_1400017d0(&UNK_140004650);
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    FUN_140001710(&UNK_140004678);
  }
  if (iStack_a8 != -0x1e600000) {
    FUN_1400017d0(&UNK_140004690);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  if (iStack_a4 != -0x1e600000) {
    FUN_1400017d0(&UNK_1400046b8);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  func_0x0001400021c0(0xc,0);
  uVar5 = (ulonglong)uStack_80;
  uVar7 = uStack_9c & 0xff000000;
  if (uVar7 == 0xeb000000) {
    uVar5 = uVar5 + 0x80;
    uStack_94 = uStack_94 - 0x80;
  }
  lVar3 = func_0x000140002232(param_1);
  if (lVar3 - 0x80U < (ulonglong)uStack_94) {
DAT_140001446:
    FUN_1400017d0(&UNK_1400046e8);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  uVar6 = uStack_94 + uVar5;
  puStack_b8 = (undefined *)CONCAT44(puStack_b8._4_4_,1);
  func_0x000140002208(param_1,0x80,uVar5,uVar6);
  puStack_b8 = &UNK_1400046f8;
  FUN_1400015d0(1,uVar5,uVar6,&UNK_140004700);
  lVar3 = (ulonglong)uStack_94 + 0x80;
  if (uStack_90 != 0) {
    lVar4 = func_0x000140002232(param_1);
    if ((ulonglong)(lVar4 - lVar3) < (ulonglong)uStack_90) goto DAT_140001446;
    uVar5 = (ulonglong)uStack_74;
    if ((uStack_78 & 0x100) == 0) {
      uVar5 = uVar6;
    }
    uVar6 = uStack_90 + uVar5;
    puStack_b8 = (undefined *)CONCAT44(puStack_b8._4_4_,1);
    func_0x000140002208(param_1,lVar3,uVar5,uVar6);
    puStack_b8 = &UNK_140004708;
    FUN_1400015d0(2,uVar5,uVar6,&UNK_140004710);
    lVar3 = lVar3 + (ulonglong)uStack_90;
  }
  if (uStack_88 != 0) {
    puStack_b8 = &UNK_140004718;
    FUN_1400015d0(3,uVar6,uVar6 + uStack_88,&UNK_14000471c);
  }
  func_0x00014000220e();
  if (uVar7 == 0xeb000000) {
    uStack_9c = uStack_80 + 0x14 + (uStack_9c & 0xffffff) * 4;
  }
  func_0x0001400021c0(0xe,1);
  func_0x0001400021c0(0xf,uStack_9c);
  func_0x0001400021c0(0x10);
  uVar7 = uStack_8c;
  lVar4 = func_0x000140002232(param_1);
  uVar5 = lVar4 - lVar3;
  if ((longlong)uVar5 < 0) {
    uVar5 = 0;
code_r0x000140001346:
    uStack_8c = (uint)uVar5;
    puStack_b8 = (undefined *)(uVar5 & 0xffffffff);
    puStack_b0 = &UNK_140004818;
    iVar2 = FUN_140001510(1,&UNK_1400047c0,&UNK_140004728,uVar7);
    if (iVar2 != 1) {
      FUN_1400017d0(0);
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    uVar6 = (ulonglong)uStack_8c;
  }
  else {
    uVar6 = (ulonglong)uStack_8c;
    if (uStack_8c == 0) goto code_r0x000140001417;
    if ((0xffffffffffffffff / uVar6 == 0) || (uVar5 < uVar6)) goto code_r0x000140001346;
  }
  if ((int)uVar6 != 0) {
    FUN_140001710(&UNK_140004740,uVar6,lVar3);
    uVar5 = func_0x00014000219c(uStack_8c,1);
    if (uVar5 == 0) {
      FUN_140001930(&UNK_140004788);
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    func_0x000140002238(param_1,lVar3,0);
    func_0x000140002226(param_1,uVar5,uStack_8c);
    uVar8 = (ulonglong)uStack_8c;
    for (uVar6 = uVar5; uVar6 < uVar8 + uVar5; uVar6 = uVar6 + lVar3) {
      lVar3 = FUN_140001960(uVar6,(uVar8 + uVar5) - uVar6,0);
      if (lVar3 == 0) {
        FUN_140002160(&UNK_1400047a0);
        break;
      }
    }
    func_0x0001400021a2(uVar5);
  }
code_r0x000140001417:
  FUN_1400022d0(uStack_28 ^ (ulonglong)auStack_d8);
  return;
}

