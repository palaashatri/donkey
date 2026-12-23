// requested: 0x140001000
// resolved: FUN_140001000 @ 140001000


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001000(undefined8 param_1,ushort param_2)

{
  undefined4 uVar1;
  int iVar2;
  undefined8 uVar3;
  longlong lVar4;
  ulonglong uVar5;
  longlong lVar6;
  longlong *plVar7;
  ushort uVar8;
  undefined8 uVar9;
  longlong lVar10;
  undefined1 auStack_c8 [32];
  int iStack_a8;
  byte bStack_98;
  char acStack_97 [3];
  uint uStack_94;
  short asStack_90 [2];
  undefined1 uStack_8c;
  ushort uStack_8b;
  undefined1 auStack_88 [3];
  undefined1 uStack_85;
  ushort uStack_84;
  undefined8 uStack_80;
  undefined1 auStack_78 [4];
  ushort uStack_74;
  ushort uStack_6c;
  short sStack_6a;
  ushort uStack_66;
  undefined2 uStack_64;
  short sStack_62;
  ushort uStack_60;
  undefined2 uStack_5e;
  undefined2 uStack_5c;
  ushort uStack_56;
  ushort uStack_54;
  ushort uStack_52;
  int iStack_4c;
  char cStack_42;
  ulonglong uStack_38;
  
  uStack_38 = _DAT_14000a040 ^ (ulonglong)auStack_c8;
  func_0x0001400052e3(3,2,0);
  func_0x0001400053a9(&UNK_1400081b8,1);
  if ((param_2 & 0x10) != 0) {
    uRam000000014000a030 = uRam000000014000a030 | 0x10;
  }
  lVar10 = 0;
  uStack_94 = 0;
  uRam000000014000a164 = param_2;
  func_0x000140005421(param_1,0,0);
  func_0x00014000540f(param_1,asStack_90,2);
  if (asStack_90[0] != 0x454e) {
    func_0x000140005421(param_1,0x3c,0);
    func_0x000140005415(param_1,&uStack_94,4);
  }
  func_0x000140005421(param_1,uStack_94,0);
  func_0x00014000540f(param_1,auStack_78,0x40);
  uRam000000014000a160 = (uint)(cStack_42 == '\x01');
  func_0x0001400052e9(0x14000a038,&UNK_1400081c0,0,1);
  func_0x0001400052f5(uRam000000014000a038,auStack_78,0x40);
  func_0x0001400052dd(0xc,0);
  if ((cStack_42 == '\x02') && ((uStack_6c & 0x800) != 0)) {
    FUN_140005190(&UNK_1400081d0);
  }
  iVar2 = FUN_140002b80(auStack_78,param_1,(ulonglong)uStack_56 + (ulonglong)uStack_94,uStack_5c);
  if (iVar2 == 0) goto DAT_1400015d7;
  uVar9 = 0xffffffffffffffff;
  if (sStack_6a != 0) {
    uVar3 = func_0x0001400052fb(uRam000000014000a038,sStack_6a,0x41);
    lVar4 = func_0x000140005343(uVar3);
    uVar3 = 0xffffffffffffffff;
    if (lVar4 != 0) {
      uVar3 = *(undefined8 *)(lVar4 + 0x30);
    }
    func_0x0001400053eb(uVar3);
  }
  if (((uRam000000014000a164 & 2) != 0) && (uStack_54 != uStack_52)) {
    FUN_140005190(&UNK_1400081f0);
    iVar2 = FUN_1400025b0(param_1,(ulonglong)uStack_54 + (ulonglong)uStack_94);
    if (iVar2 == 0) goto DAT_1400015d7;
  }
  uVar3 = FUN_140003d40(param_1,(ulonglong)uStack_52 + (ulonglong)uStack_94);
  uStack_80 = 0xffffffffffffffff;
  func_0x0001400052e9(&uStack_80,0,0,1);
  iVar2 = FUN_140004360(param_1,uStack_94,auStack_78,uStack_80);
  if (iVar2 == 0) goto DAT_1400015d7;
  FUN_140005190(&UNK_140008208);
  iVar2 = 0;
  func_0x000140005421(param_1,(ulonglong)uStack_74 + (ulonglong)uStack_94,0);
  func_0x00014000540f(param_1,&bStack_98,1);
  while (bStack_98 != 0) {
    func_0x00014000540f(param_1,acStack_97,1);
    if ((acStack_97[0] == -2) || (acStack_97[0] != -1)) {
      if (acStack_97[0] == '\0') {
        iVar2 = iVar2 + (uint)bStack_98;
      }
      else {
        uVar8 = 0;
        if (bStack_98 != 0) {
          do {
            func_0x00014000540f(param_1,&uStack_8c,3);
            iVar2 = iVar2 + 1;
            lVar4 = func_0x0001400052fb(uRam000000014000a038,acStack_97[0],0x41);
            iStack_a8 = iVar2;
            FUN_140004f30(1,(ulonglong)uStack_8b + lVar4,uStack_8c,uVar3);
            uVar8 = uVar8 + 1;
          } while (uVar8 < bStack_98);
        }
      }
    }
    else {
      uVar8 = 0;
      if (bStack_98 != 0) {
        do {
          func_0x00014000540f(param_1,auStack_88,6);
          iVar2 = iVar2 + 1;
          lVar4 = func_0x0001400052fb(uRam000000014000a038,uStack_85,0x41);
          iStack_a8 = iVar2;
          FUN_140004f30(0,(ulonglong)uStack_84 + lVar4,auStack_88[0],uVar3);
          uVar8 = uVar8 + 1;
        } while (uVar8 < bStack_98);
      }
    }
    func_0x00014000540f(param_1,&bStack_98,1);
  }
  FUN_140001cc0(param_1,(ulonglong)uStack_52 + (ulonglong)uStack_94);
  FUN_140001cc0(param_1,(longlong)iStack_4c);
  func_0x0001400052b9(uVar3);
  FUN_140005190(&UNK_140008228);
  FUN_140001d90(param_1,auStack_78,(ulonglong)uStack_56 + (ulonglong)uStack_94,uStack_80);
  func_0x0001400052ef(&uStack_80);
  if (sStack_62 == 0) {
    func_0x0001400052dd(0xe,0xffffffffffffffff);
    func_0x0001400052dd(0xf,0xffffffffffffffff);
  }
  else {
    uVar5 = func_0x0001400052fb(uRam000000014000a038,sStack_62,0x41);
    func_0x0001400052dd(0xe,uVar5 >> 4);
    func_0x0001400052dd(0xf,uStack_64);
    lVar6 = func_0x0001400052d7(0xf);
    uVar3 = func_0x0001400052d7(0xe);
    lVar4 = func_0x000140005331(uVar3);
    lVar6 = lVar4 * 0x10 + lVar6;
    if ((cStack_42 == '\x02') && ((uStack_6c & 0x800) != 0)) {
      iStack_a8 = 0;
      func_0x0001400053f7(lVar6,lVar6,&UNK_140008240,0);
      plVar7 = (longlong *)func_0x000140005349();
      if (plVar7 != (longlong *)0x0) {
        uVar3 = FUN_140003460(*plVar7);
        func_0x0001400052dd(0x10,uVar3);
        func_0x0001400052dd(0xe,plVar7[6]);
        lVar6 = func_0x0001400052d7(0x10);
        lVar6 = lVar6 - *plVar7;
        uVar3 = 0xf;
        goto code_r0x0001400014c3;
      }
    }
    else {
      uVar3 = 0x10;
code_r0x0001400014c3:
      func_0x0001400052dd(uVar3,lVar6);
    }
    if (sStack_6a != 0) {
      uVar3 = func_0x0001400052fb(uRam000000014000a038,sStack_6a,0x41);
      lVar4 = func_0x000140005343(uVar3);
      if (lVar4 != 0) {
        uVar9 = *(undefined8 *)(lVar4 + 0x30);
      }
    }
    lVar4 = func_0x0001400053a3();
    uVar1 = *(undefined4 *)(lVar4 + 0x54);
    uVar3 = func_0x0001400052d7(0x10);
    iStack_a8 = CONCAT31(iStack_a8._1_3_,1);
    func_0x0001400053e5(uVar3,uVar1,uVar9,4);
  }
  uVar5 = func_0x0001400052fb(uRam000000014000a038,uStack_5e,0x41);
  func_0x0001400052dd(0xd,uVar5 >> 4);
  uVar5 = (ulonglong)uStack_60;
  if (uStack_60 == 0) {
    if (sStack_6a != 0) {
      uVar9 = func_0x0001400052fb(uRam000000014000a038,sStack_6a,0x41);
      lVar4 = func_0x000140005343(uVar9);
      if (((lVar4 != 0) && (*(longlong *)(lVar4 + 0x30) != -1)) &&
         (plVar7 = (longlong *)func_0x000140005337(), plVar7 != (longlong *)0x0)) {
        lVar10 = plVar7[1] - *plVar7;
      }
    }
    uVar5 = (ulonglong)uStack_66 + lVar10;
  }
  func_0x0001400052dd(0x11,uVar5);
DAT_1400015d7:
  FUN_140005510(uStack_38 ^ (ulonglong)auStack_c8);
  return;
}

