// requested: lex_print_token
// resolved: lex_print_token @ 10035c8b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void lex_print_token(undefined8 *param_1,undefined8 *param_2)

{
  ushort uVar1;
  longlong lVar2;
  ulonglong uVar3;
  undefined1 *puVar4;
  ulonglong *puVar5;
  char cVar6;
  uint uVar7;
  undefined *puVar8;
  undefined *puVar9;
  longlong lVar10;
  char *pcVar11;
  uint uVar12;
  undefined1 auStack_468 [32];
  undefined *puStack_448;
  longlong lStack_440;
  undefined8 uStack_438;
  char acStack_430 [24];
  undefined1 uStack_418;
  undefined1 auStack_417 [1022];
  undefined1 uStack_19;
  ulonglong auStack_18 [2];
  
                    /* 0x35c8b0  1057  lex_print_token */
  auStack_18[0] = _DAT_101fb7140 ^ (ulonglong)auStack_468;
  uVar1 = *(ushort *)(param_2 + 3);
  switch(uVar1) {
  case 1:
    FUN_10002b4d0(param_1,&UNK_1019c1390,5);
    break;
  case 2:
code_r0x00010035cacc:
    if (param_1 == param_2) break;
    lVar10 = param_2[1] + -1;
    if (param_2[1] == 0) {
      lVar10 = 0;
    }
    if (lVar10 != 0) {
      FUN_10002b4d0(param_1,*param_2);
      break;
    }
    goto code_r0x00010035cb83;
  case 3:
    FUN_10002cc20(param_1,&UNK_1019910c4,param_2[4]);
    break;
  case 4:
    puStack_448 = (undefined *)0x0;
    lStack_440 = 0;
    uStack_438 = 0;
    lVar2 = param_2[1];
    lVar10 = lVar2 + -1;
    if (lVar2 == 0) {
      lVar10 = 0;
    }
    puVar8 = &UNK_10198c24b;
    if (lVar2 != 0) {
      puVar8 = (undefined *)*param_2;
    }
    func_0x000100425ce0(&puStack_448,puVar8,lVar10);
    puVar8 = &UNK_10198c24b;
    if (lStack_440 != 0) {
      puVar8 = puStack_448;
    }
    puVar9 = &UNK_10198f3cf;
    if (*(char *)(param_2 + 5) != '\0') {
      puVar9 = &UNK_10199f110;
    }
    FUN_10002cc20(param_1,&UNK_10199f114,puVar9,puVar8);
    if (puStack_448 != (undefined *)0x0) {
      lStack_440 = 0;
      func_0x0001003afc60();
    }
    break;
  case 5:
    uVar3 = param_2[4];
    if (uVar3 == 0) {
      FUN_10002b4d0(param_1,&UNK_1019c13b4,4);
    }
    else {
      uVar7 = 1;
      uVar12 = 1;
      if ((longlong)(char)uVar3 != uVar3) {
        uVar12 = 8;
      }
      pcVar11 = acStack_430;
      do {
        cVar6 = (char)(uVar3 >> (((char)uVar12 - (char)uVar7) * '\b' & 0x3fU));
        if (cVar6 != '\0') {
          *pcVar11 = cVar6;
          pcVar11 = pcVar11 + 1;
        }
        uVar7 = uVar7 + 1;
      } while (uVar7 <= uVar12);
      *pcVar11 = '\0';
      str2user(&uStack_418,acStack_430,0x400);
      FUN_10002cc20(param_1,&UNK_1019c13bc,&uStack_418);
    }
    break;
  case 6:
    puVar8 = &UNK_10198c24b;
    if (param_2[1] != 0) {
      puVar8 = (undefined *)*param_2;
    }
    FUN_10002cc20(param_1,&UNK_1019c1398,puVar8);
    break;
  case 7:
    realtoasc(&uStack_418,0x400,param_2 + 6,0x32);
    goto code_r0x00010035cb62;
  case 8:
    FUN_10002cc20(param_1,&UNK_1019c13a8,param_2[6]);
    break;
  default:
    if (uVar1 < 0x400) {
      if (0x7f < uVar1) goto code_r0x00010035cacc;
    }
    else if (uVar1 == 0x2e5c) {
      FUN_10002b4d0(param_1,&UNK_10198fc6c,3);
      break;
    }
    puVar4 = &uStack_418;
    if ((uVar1 & 0xff00) != 0) {
      uStack_418 = (undefined1)(uVar1 >> 8);
      puVar4 = auStack_417;
    }
    *puVar4 = (char)uVar1;
    puVar5 = (ulonglong *)(puVar4 + 1);
    if (auStack_18 <= puVar5) {
      puVar5 = (ulonglong *)&uStack_19;
      uStack_19 = 0;
    }
    *(undefined1 *)puVar5 = 0;
code_r0x00010035cb62:
    lVar10 = func_0x0001015f0e20(&uStack_418);
    if (lVar10 == 0) {
code_r0x00010035cb83:
      param_1[1] = 0;
    }
    else {
      FUN_10002b4d0(param_1,&uStack_418,lVar10);
    }
  }
  FUN_1015efaf0(auStack_18[0] ^ (ulonglong)auStack_468);
  return;
}

