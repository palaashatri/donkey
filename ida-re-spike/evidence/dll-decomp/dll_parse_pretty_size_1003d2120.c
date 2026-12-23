// requested: parse_pretty_size
// resolved: parse_pretty_size @ 1003d2120


/* WARNING: Removing unreachable block (ram,0x0001003d22ee) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

bool parse_pretty_size(ulonglong *param_1,ulonglong param_2)

{
  longlong lVar1;
  char cVar2;
  int iVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  undefined *puVar6;
  longlong lVar7;
  bool bVar8;
  double dVar9;
  int aiStackX_10 [2];
  float afStackX_18 [2];
  ulonglong uStackX_20;
  undefined *puStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  
                    /* 0x3d2120  1282  parse_pretty_size */
  uStackX_20 = 0;
  bVar8 = param_2 != 0;
  uVar4 = 0;
  if (param_2 == 0) goto code_r0x0001003d23d2;
  iVar3 = func_0x0001015f0e32(param_2,&UNK_1019c9068);
  if (iVar3 == 0) {
    uVar4 = 0xffffffffffffffff;
    goto code_r0x0001003d23d2;
  }
  uVar4 = func_0x0001015f0dd2(param_2,0);
  bVar8 = param_2 < uVar4;
  if (uVar4 <= param_2) {
    uVar4 = uStackX_20;
    goto code_r0x0001003d23d2;
  }
  uVar5 = 1;
  cVar2 = *(char *)(uVar4 - 1);
  if (cVar2 == 'G') {
    uVar5 = 0x40000000;
  }
  else if (cVar2 == 'M') {
    uVar5 = 0x100000;
  }
  else if (cVar2 == 'T') {
    uVar5 = 0x10000000000;
  }
  else if (cVar2 == 'k') {
    uVar5 = 0x400;
  }
  lVar7 = (uVar4 - (1 < uVar5)) - param_2;
  puStack_58 = (undefined *)0x0;
  lStack_50 = 0;
  uStack_48 = 0;
  if (lVar7 != 0) {
    lVar1 = lVar7 + 1;
    if (lVar1 != 0) {
      puStack_58 = (undefined *)qvector_reserve(&puStack_58,0,lVar1,1);
    }
    lStack_50 = lVar1;
    func_0x0001015f0dc6(puStack_58,param_2,lVar7);
    puStack_58[lVar7] = 0;
  }
  puVar6 = &UNK_10198c24b;
  if (lStack_50 != 0) {
    puVar6 = puStack_58;
  }
  lVar7 = func_0x0001015f0dd2(puVar6,0x2e);
  if ((lVar7 == 0) || (lVar7 - (longlong)puVar6 == -1)) {
    puVar6 = &UNK_10198c24b;
    if (lStack_50 != 0) {
      puVar6 = puStack_58;
    }
    lVar7 = func_0x0001015f0dd2(puVar6,0x2c);
    if ((lVar7 != 0) && (lVar7 - (longlong)puVar6 != -1)) goto code_r0x0001003d2287;
    puVar6 = &UNK_10198c24b;
    if (lStack_50 != 0) {
      puVar6 = puStack_58;
    }
    iVar3 = qsscanf(puVar6,&UNK_1019c9078,&uStackX_20,aiStackX_10);
    if (iVar3 == 1) {
      lVar7 = lStack_50 + -1;
      if (lStack_50 == 0) {
        lVar7 = 0;
      }
      if (aiStackX_10[0] != lVar7) goto code_r0x0001003d23af;
      if (uStackX_20 == 0) {
        bVar8 = true;
        uStackX_20 = 0;
      }
      else {
        bVar8 = uVar5 <= 0xffffffffffffffff / uStackX_20;
        if (uVar5 <= 0xffffffffffffffff / uStackX_20) {
          uStackX_20 = uStackX_20 * uVar5;
        }
      }
      goto code_r0x0001003d23b6;
    }
code_r0x0001003d23af:
    bVar8 = false;
  }
  else {
code_r0x0001003d2287:
    afStackX_18[0] = 0.0;
    puVar6 = &UNK_10198c24b;
    if (lStack_50 != 0) {
      puVar6 = puStack_58;
    }
    iVar3 = qsscanf(puVar6,&UNK_1019c9070,afStackX_18,aiStackX_10);
    if (iVar3 != 1) goto code_r0x0001003d23af;
    lVar7 = lStack_50 + -1;
    if (lStack_50 == 0) {
      lVar7 = 0;
    }
    if (aiStackX_10[0] != lVar7) goto code_r0x0001003d23af;
    bVar8 = true;
    dVar9 = (double)afStackX_18[0] * (double)uVar5;
    lVar7 = 0;
    if ((_UNK_10199d5e8 <= dVar9) && (dVar9 = dVar9 - _UNK_10199d5e8, dVar9 < _UNK_10199d5e8)) {
      lVar7 = -0x8000000000000000;
    }
    uStackX_20 = (longlong)dVar9 + lVar7;
  }
code_r0x0001003d23b6:
  uVar4 = uStackX_20;
  if (puStack_58 != (undefined *)0x0) {
    lStack_50 = 0;
    func_0x0001003afc60();
    uVar4 = uStackX_20;
  }
code_r0x0001003d23d2:
  if ((bVar8 != false) && (param_1 != (ulonglong *)0x0)) {
    *param_1 = uVar4;
  }
  return bVar8;
}

