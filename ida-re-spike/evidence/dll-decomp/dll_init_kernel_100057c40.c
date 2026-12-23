// requested: init_kernel
// resolved: init_kernel @ 100057c40


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void init_kernel(code *param_1,int *param_2,undefined8 param_3)

{
  char *pcVar1;
  undefined8 uVar2;
  undefined8 *puVar3;
  char cVar4;
  undefined4 uVar5;
  int iVar6;
  undefined8 uVar7;
  longlong lVar8;
  code *pcVar9;
  undefined8 *puVar10;
  uint uVar11;
  int iVar12;
  int iVar13;
  uint *puVar14;
  undefined8 *puVar15;
  undefined *puVar16;
  uint uVar17;
  undefined1 auStack_268 [32];
  undefined8 uStack_248;
  int aiStack_238 [2];
  undefined *puStack_230;
  longlong lStack_228;
  undefined8 uStack_220;
  uint auStack_218 [16];
  undefined8 auStack_1d8 [16];
  undefined1 auStack_158 [272];
  ulonglong uStack_48;
  
                    /* 0x57c40  949  init_kernel */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_268;
  _callui = param_1;
  cVar4 = gen_rand_buf(auStack_218,0x40);
  if (cVar4 == '\0') {
    uVar5 = _time64(0);
    srand(uVar5);
    uVar11 = 0;
    puVar14 = auStack_218;
    do {
      uVar17 = rand();
      *puVar14 = uVar17;
      uVar11 = uVar11 + 1;
      puVar14 = puVar14 + 1;
    } while (uVar11 < 0x10);
  }
  else {
    srand(auStack_218[0]);
  }
  if (under_debugger == '\0') {
    uVar11 = 0;
    puVar10 = auStack_1d8;
    puVar14 = auStack_218;
    do {
      uVar7 = qalloc(*puVar14 & 0xfff);
      *puVar10 = uVar7;
      uVar11 = uVar11 + 1;
      puVar14 = puVar14 + 1;
      puVar10 = puVar10 + 1;
    } while (uVar11 < 0x10);
    uVar11 = auStack_218[0] & 7;
    uVar17 = 0;
    puVar10 = auStack_1d8;
    puVar14 = auStack_218;
    do {
      if (uVar11 == 0) break;
      if ((*puVar14 & 1) == 0) {
        func_0x0001003afc60(*puVar10);
        *puVar10 = 0;
        uVar11 = uVar11 - 1;
      }
      uVar17 = uVar17 + 1;
      puVar14 = puVar14 + 1;
      puVar10 = puVar10 + 1;
    } while (uVar17 < 0x10);
  }
  lVar8 = GetModuleHandleA(&UNK_101990c48);
  if (lVar8 != 0) {
    pcVar9 = (code *)GetProcAddress(lVar8,&UNK_101990c58);
    if (pcVar9 != (code *)0x0) {
      (*pcVar9)(&UNK_10198f3cf);
    }
  }
  _set_invalid_parameter_handler(_guard_check_icall);
  FUN_10009edd0();
  func_0x0001003b4090(0);
  uRam0000000101fddab0 = (*_callui)(0x35);
  uStack_248 = 0;
  lVar8 = (*_callui)(7,0x1da11b00000000,0,0);
  if (lVar8 < 1) {
    qsetenv(&UNK_101990da0,&UNK_101990d98);
  }
  func_0x0001003185c0(FUN_1002a08c0);
  aiStack_238[0] = *param_2;
  puVar10 = (undefined8 *)FUN_1003bf930(aiStack_238,aiStack_238[0],param_3);
  puStack_230 = (undefined *)0x0;
  lStack_228 = 0;
  uStack_220 = 0;
  cVar4 = qgetenv(&UNK_101990c98,&puStack_230);
  if (cVar4 != '\0') {
    puVar16 = &UNK_10198c24b;
    if (lStack_228 != 0) {
      puVar16 = puStack_230;
    }
    uStack_248 = 0;
    qmakepath(auStack_158,0x104,puVar16,&UNK_101990ca0);
    cVar4 = qfileexist(auStack_158);
    if (cVar4 == '\0') {
      uVar7 = func_0x00010002b570(&puStack_230);
      FUN_10033c4b0(&UNK_101990cb0,uVar7);
code_r0x000100058049:
      FUN_1000524a0(0x5a0);
      pcVar9 = (code *)swi(3);
      (*pcVar9)();
      return;
    }
  }
  if (puStack_230 != (undefined *)0x0) {
    lStack_228 = 0;
    func_0x0001003afc60();
  }
  FUN_10033c350(&UNK_101990ca0,aiStack_238,puVar10);
  FUN_1000e46f0();
  FUN_1000a5090();
  FUN_10011dae0();
  FUN_10011f9c0();
  FUN_100125b00();
  FUN_10034a980();
  lVar8 = (*_callui)(0x5f);
  if (lVar8 != 0) {
    lRam0000000101fddab8 = lVar8;
  }
  iVar12 = 1;
  if (1 < aiStack_238[0]) {
    iVar13 = 2;
    iVar6 = aiStack_238[0];
    puVar3 = puVar10;
    do {
      pcVar1 = (char *)puVar3[1];
      if (*pcVar1 != '-') break;
      puVar15 = puVar3 + 1;
      if (pcVar1[1] == 'O') {
        cVar4 = FUN_1000573c0(pcVar1 + 2);
        if (cVar4 == '\0') goto code_r0x000100058049;
        func_0x0001015f0dc6(puVar10 + iVar12,puVar10 + iVar13,
                            (longlong)(aiStack_238[0] - iVar12) << 3);
        iVar12 = iVar12 + -1;
        iVar13 = iVar13 + -1;
        iVar6 = aiStack_238[0] + -1;
        puVar15 = puVar3;
        aiStack_238[0] = iVar6;
      }
      iVar12 = iVar12 + 1;
      iVar13 = iVar13 + 1;
      puVar3 = puVar15;
    } while (iVar12 < iVar6);
  }
  lVar8 = func_0x0001002a0730();
  uVar7 = *(undefined8 *)(lVar8 + 0x210);
  vcred_init(uVar7);
  FUN_1000578e0(uVar7,&UNK_101990c6c);
  cVar4 = func_0x00010005ec30();
  if (cVar4 == '\0') {
    FUN_10005e660(0x101f6c5b8);
  }
  lVar8 = func_0x0001002a0730();
  uVar7 = *(undefined8 *)(lVar8 + 0x218);
  FUN_100374910(uVar7,1);
  lVar8 = func_0x0001002a0730();
  uVar2 = *(undefined8 *)(lVar8 + 0x220);
  FUN_100374910(uVar2,0);
  FUN_1000578e0(uVar7,&UNK_101990c74);
  FUN_1000578e0(uVar2,&UNK_101990c80);
  lVar8 = func_0x0001002a0730();
  lVar8 = *(longlong *)(lVar8 + 0x238);
  FUN_10002b4d0(lVar8 + 8,&UNK_101990bd0,0x10);
  *(undefined2 *)(lVar8 + 0x20) = 0x1bb;
  FUN_100374bd0(lVar8);
  FUN_1000578e0(lVar8,&UNK_101990c94);
  qatexit(term_kernel);
  *param_2 = aiStack_238[0];
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_268);
  return;
}

