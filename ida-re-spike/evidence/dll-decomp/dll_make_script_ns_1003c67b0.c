// requested: make_script_ns
// resolved: make_script_ns @ 1003c67b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void make_script_ns(longlong *param_1,longlong param_2,undefined8 param_3)

{
  char cVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  undefined *puVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  undefined *puVar8;
  undefined1 auStack_1c8 [32];
  undefined *puStack_1a8;
  ulonglong uStack_1a0;
  ulonglong uStack_198;
  undefined *puStack_190;
  ulonglong uStack_188;
  ulonglong uStack_180;
  undefined *puStack_178;
  ulonglong uStack_170;
  ulonglong uStack_168;
  char acStack_158 [272];
  ulonglong uStack_48;
  
                    /* 0x3c67b0  1116  make_script_ns */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_1c8;
  puStack_190 = (undefined *)0x0;
  uStack_188 = 0;
  uStack_180 = 0;
  lVar3 = func_0x0001003b49f0(param_3);
  lVar4 = get_file_ext(lVar3);
  if (lVar4 == 0) {
    if ((lVar3 == 0) || (lVar4 = func_0x0001015f0e20(lVar3), lVar4 == 0)) {
      uStack_188 = 0;
    }
    else {
      uVar6 = lVar4 + 1;
      if (uStack_180 < uVar6) {
        puStack_190 = (undefined *)qvector_reserve(&puStack_190,puStack_190,uVar6,1);
      }
      uStack_188 = uVar6;
      func_0x0001015f0dc6(puStack_190,lVar3,lVar4);
      puStack_190[lVar4] = 0;
    }
  }
  else {
    uVar7 = lVar4 - lVar3;
    lVar4 = uVar7 - 1;
    puStack_178 = (undefined *)0x0;
    uStack_170 = 0;
    uStack_168 = 0;
    uVar6 = 0;
    if (lVar4 != 0) {
      if (uVar7 != 0) {
        puStack_178 = (undefined *)qvector_reserve(&puStack_178,0,uVar7,1);
      }
      uStack_170 = uVar7;
      func_0x0001015f0dc6(puStack_178,lVar3,lVar4);
      puStack_178[lVar4] = 0;
      uVar6 = uStack_168;
    }
    uVar7 = uStack_170;
    puVar5 = puStack_178;
    puStack_178 = (undefined *)0x0;
    uStack_170 = 0;
    uStack_168 = 0;
    if (puStack_190 != (undefined *)0x0) {
      uStack_188 = 0;
      func_0x0001003afc60(puStack_190);
    }
    puStack_190 = puVar5;
    uStack_188 = uVar7;
    uStack_180 = uVar6;
    if (puStack_178 != (undefined *)0x0) {
      uStack_170 = 0;
      func_0x0001003afc60();
    }
  }
  puStack_1a8 = (undefined *)0x0;
  uStack_1a0 = 0;
  uStack_198 = 0;
  if (param_2 != 0) {
    lVar3 = func_0x0001015f0e20(param_2);
    uVar6 = lVar3 + 1;
    puVar5 = (undefined *)0x0;
    if (uVar6 != 0) {
      puVar5 = (undefined *)qvector_reserve(&puStack_1a8,0,uVar6,1);
      puStack_1a8 = puVar5;
    }
    uStack_1a0 = uVar6;
    func_0x0001015f0dc6(puVar5,param_2,lVar3);
    puStack_1a8[lVar3] = 0;
  }
  if (uStack_1a0 < 2) {
    qstrncpy(acStack_158,param_3,0x104);
    cVar1 = qdirname(acStack_158,0x104,acStack_158);
    while( true ) {
      if ((((cVar1 == '\0') || (acStack_158[0] == '\0')) ||
          (lVar3 = func_0x0001003b49f0(acStack_158), lVar3 == 0)) ||
         (lVar4 = func_0x0001015f0e20(lVar3), lVar4 == 0)) goto code_r0x0001003c6acb;
      iVar2 = func_0x0001015f0e32(lVar3,&UNK_101990288);
      if (((iVar2 == 0) || (iVar2 = func_0x0001015f0e32(lVar3,&UNK_101994d68), iVar2 == 0)) ||
         (iVar2 = func_0x0001015f0e32(lVar3,&UNK_1019b22c0), iVar2 == 0)) break;
      cVar1 = qdirname(acStack_158,0x104,acStack_158);
    }
    lVar4 = func_0x0001015f0e20(lVar3);
    if (lVar4 == 0) {
      uStack_1a0 = 0;
    }
    else {
      uVar6 = lVar4 + 1;
      if (uStack_198 < uVar6) {
        puStack_1a8 = (undefined *)qvector_reserve(&puStack_1a8,puStack_1a8,uVar6,1);
      }
      uStack_1a0 = uVar6;
      func_0x0001015f0dc6(puStack_1a8,lVar3,lVar4);
      puStack_1a8[lVar4] = 0;
    }
code_r0x0001003c6acb:
    if (uStack_1a0 < 2) {
      if (uStack_198 < 7) {
        puStack_1a8 = (undefined *)qvector_reserve(&puStack_1a8,puStack_1a8,7,1);
      }
      uStack_1a0 = 7;
      func_0x0001015f0dc6(puStack_1a8,&UNK_1019c8784,6);
      puStack_1a8[6] = 0;
    }
  }
  puVar5 = &UNK_10198c24b;
  if (uStack_188 != 0) {
    puVar5 = puStack_190;
  }
  puVar8 = &UNK_10198c24b;
  if (uStack_1a0 != 0) {
    puVar8 = puStack_1a8;
  }
  FUN_10002cc20(param_1,&UNK_1019c8790,puVar8,puVar5);
  uVar6 = 0;
  do {
    while( true ) {
      uVar7 = param_1[1] - 1;
      if (param_1[1] == 0) {
        uVar7 = 0;
      }
      if (uVar7 <= uVar6) {
        if (puStack_1a8 != (undefined *)0x0) {
          uStack_1a0 = 0;
          func_0x0001003afc60();
          puStack_1a8 = (undefined *)0x0;
          uStack_198 = 0;
        }
        if (puStack_190 != (undefined *)0x0) {
          uStack_188 = 0;
          func_0x0001003afc60();
        }
        FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_1c8);
        return;
      }
      lVar3 = *param_1;
      cVar1 = *(char *)(lVar3 + uVar6);
      if (cVar1 < 'a') break;
      if (cVar1 < '{') goto code_r0x0001003c6bae;
      *(undefined1 *)(lVar3 + uVar6) = 0x5f;
      uVar6 = uVar6 + 1;
    }
    if ((0x2f < (byte)(cVar1 - 0x30U)) ||
       ((0x87fffffe03ffU >> ((ulonglong)(byte)(cVar1 - 0x30U) & 0x3f) & 1) == 0)) {
      *(undefined1 *)(lVar3 + uVar6) = 0x5f;
    }
code_r0x0001003c6bae:
    uVar6 = uVar6 + 1;
  } while( true );
}

