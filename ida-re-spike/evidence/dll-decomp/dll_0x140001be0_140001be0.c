// requested: 0x140001be0
// resolved: FUN_140001be0 @ 140001be0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001be0(undefined8 param_1,longlong param_2,int *param_3)

{
  undefined2 uVar1;
  char cVar2;
  longlong lVar3;
  longlong lVar4;
  ulonglong *puVar5;
  ulonglong *puVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  undefined1 auStack_358 [32];
  undefined **ppuStack_338;
  undefined4 auStack_328 [2];
  undefined *puStack_320;
  undefined *puStack_318;
  longlong lStack_310;
  longlong lStack_308;
  undefined8 uStack_300;
  int iStack_2d0;
  undefined2 uStack_2cc;
  undefined2 uStack_2ca;
  ushort uStack_2bc;
  uint uStack_1e8;
  int iStack_c8;
  short asStack_b8 [16];
  undefined4 uStack_98;
  ulonglong uStack_48;
  
  uStack_48 = _DAT_14002e080 ^ (ulonglong)auStack_358;
  auStack_328[0] = 0;
  lVar3 = func_0x00014002129b(param_3,asStack_b8,0x1c);
  if (lVar3 != 0x1c) goto code_r0x000140001fa7;
  if (asStack_b8[0] != 0x4550) {
    if (asStack_b8[0] == 0x5a56) {
      func_0x0001400212ad(param_3,0,0);
      lVar3 = func_0x00014002129b(param_3,&uStack_98,0x28);
      uVar1 = uStack_98._2_2_;
      if (lVar3 == 0x28) {
        lVar3 = func_0x00014000cf10(uStack_98._2_2_);
        if (lVar3 == 0) {
          FUN_1400124f0(param_1,&UNK_140023760,uVar1);
        }
        else {
          FUN_1400124f0(param_1,&UNK_140023740,lVar3);
        }
        lVar3 = func_0x00014000d250(uStack_98._2_2_);
        if ((lVar3 == 0) || (lVar4 = func_0x0001400225f0(lVar3), lVar4 == 0)) {
          *(undefined8 *)(param_2 + 8) = 0;
        }
        else {
          FUN_1400084b0(param_2,lVar3,lVar4);
        }
      }
      goto code_r0x000140001fa7;
    }
    if ((asStack_b8[0] != 0x5a4d) && (asStack_b8[0] != 0x4d5a)) goto code_r0x000140001fa7;
    func_0x0001400212ad(param_3,0x3c,0);
    lVar3 = func_0x00014002129b(param_3,auStack_328,4);
    if (lVar3 != 4) goto code_r0x000140001fa7;
  }
  puStack_318 = &UNK_1400238e0;
  lStack_310 = 0;
  lStack_308 = 0;
  uStack_300 = 0;
  ppuStack_338 = (undefined **)((ulonglong)ppuStack_338 & 0xffffffffffffff00);
  cVar2 = FUN_140011490(&puStack_318,param_3,auStack_328[0],1);
  uVar1 = uStack_2cc;
  if (cVar2 != '\0') {
    if (iRam000000014002e614 == 1) {
      uVar7 = (ulonglong)uStack_1e8;
      if (uStack_1e8 != 0) {
        puStack_320 = &UNK_140023888;
        if (iStack_2d0 == 0x5a56) {
          iStack_c8 = iStack_c8 + 0x28;
        }
        else {
          iStack_c8 = iStack_c8 + 0x18 + (uint)uStack_2bc;
        }
        ppuStack_338 = &puStack_320;
        FUN_140010930(&puStack_318,param_3,iStack_c8,uStack_2ca);
        lVar3 = lStack_308 + -1;
        if (-1 < lVar3) {
          puVar6 = (ulonglong *)(lVar3 * 0x20 + lStack_310);
          puVar5 = puVar6;
          lVar4 = lVar3;
          do {
            if ((*puVar5 <= uVar7) && (uVar7 < puVar5[1])) {
              if (((longlong)(int)puVar5[2] - *puVar5) + uVar7 != -1) {
                if ((param_3 == (int *)0x0) || (uVar8 = uVar7, *param_3 != 3))
                goto code_r0x000140001e70;
                goto code_r0x000140001e93;
              }
              break;
            }
            puVar5 = puVar5 + -4;
            lVar4 = lVar4 + -1;
          } while (-1 < lVar4);
        }
      }
    }
    else {
      lVar3 = func_0x00014000cf10(uStack_2cc);
      if (lVar3 == 0) {
        FUN_1400124f0(param_1,&UNK_140023708,uVar1);
      }
      else {
        FUN_1400124f0(param_1,&UNK_1400236e8,lVar3);
      }
      lVar3 = func_0x00014000d250(uStack_2cc);
      if ((lVar3 == 0) || (lVar4 = func_0x0001400225f0(lVar3), lVar4 == 0)) {
        *(undefined8 *)(param_2 + 8) = 0;
        iRam000000014002e614 = iRam000000014002e614 + 1;
      }
      else {
        FUN_1400084b0(param_2,lVar3,lVar4);
        iRam000000014002e614 = iRam000000014002e614 + 1;
      }
    }
  }
  goto code_r0x000140001e2b;
  while( true ) {
    puVar6 = puVar6 + -4;
    lVar3 = lVar3 + -1;
    if (lVar3 < 0) break;
code_r0x000140001e70:
    if ((*puVar6 <= uVar7) && (uVar7 < puVar6[1])) {
      uVar8 = ((longlong)(int)puVar6[2] - *puVar6) + uVar7;
      goto code_r0x000140001e93;
    }
  }
  uVar8 = 0xffffffffffffffff;
code_r0x000140001e93:
  if (uVar8 != 0xffffffffffffffff) {
    uVar7 = uVar8;
  }
  func_0x0001400212ad(param_3,uVar7,0);
  if (((uVar8 != 0xffffffffffffffff) &&
      (lVar3 = func_0x00014002129b(param_3,&uStack_98,0x48), lVar3 == 0x48)) && (uStack_98 == 0x48))
  {
    FUN_1400084b0(param_1,&UNK_1400236d0,0x16);
    FUN_1400084b0(param_2,&UNK_140023fec,3);
  }
code_r0x000140001e2b:
  puStack_318 = &UNK_1400238e0;
  if (lStack_310 != 0) {
    lStack_308 = 0;
    func_0x000140020ffb();
  }
code_r0x000140001fa7:
  FUN_140021710(uStack_48 ^ (ulonglong)auStack_358);
  return;
}

