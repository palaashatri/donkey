// requested: expand_vault_cmdline_macros
// resolved: expand_vault_cmdline_macros @ 1019446c0


void expand_vault_cmdline_macros
               (longlong *param_1,char *param_2,longlong param_3,undefined8 *param_4,
               undefined8 *param_5,undefined8 param_6)

{
  ulonglong uVar1;
  longlong lVar2;
  undefined *puVar3;
  char cVar4;
  longlong lVar5;
  longlong lVar6;
  char *pcVar7;
  longlong lStack_68;
  ulonglong uStack_60;
  ulonglong uStack_58;
  longlong lStack_50;
  longlong lStack_48;
  undefined8 uStack_40;
  
                    /* 0x19446c0  418  expand_vault_cmdline_macros */
  lStack_68 = 0;
  uStack_60 = 0;
  uStack_58 = 0;
code_r0x000101944710:
  while( true ) {
    lVar2 = 0;
    cVar4 = *param_2;
    pcVar7 = param_2 + 1;
    if (cVar4 == '%') break;
code_r0x0001019448f2:
    if (cVar4 == '\0') {
      lVar2 = *param_1;
      lVar6 = param_1[2];
      *param_1 = lStack_68;
      param_1[1] = uStack_60;
      param_1[2] = uStack_58;
      if (lVar2 != 0) {
        uStack_60 = 0;
        lStack_68 = lVar2;
        uStack_58 = lVar6;
        func_0x0001003afc60();
      }
      return;
    }
    lVar6 = uStack_60 - 1;
    if (uStack_60 == 0) {
      lVar6 = lVar2;
    }
    uVar1 = lVar6 + 2;
    if (uStack_58 < uVar1) {
      lStack_68 = qvector_reserve(&lStack_68,lStack_68,uVar1,1);
    }
    *(char *)(lStack_68 + lVar6) = cVar4;
    *(undefined1 *)(lStack_68 + 1 + lVar6) = 0;
    param_2 = pcVar7;
    uStack_60 = uVar1;
  }
  cVar4 = *pcVar7;
  pcVar7 = param_2 + 2;
  param_2 = pcVar7;
  switch(cVar4) {
  case '<':
    puVar3 = &UNK_101993c50;
    if (*(char *)(param_4 + 2) != '\0') {
      puVar3 = &UNK_1019aa2f8;
    }
    FUN_101940b50(&lStack_68,puVar3);
    goto code_r0x000101944710;
  default:
    goto code_r0x0001019448f2;
  case '>':
    if ((param_5 == (undefined8 *)0x0) || (*(char *)(param_5 + 2) == '\0')) {
      FUN_101940b50(&lStack_68,&UNK_101993c50);
    }
    else {
      FUN_101940b50(&lStack_68,&UNK_1019aa2f8);
    }
    goto code_r0x000101944710;
  case 'I':
    lStack_50 = 0;
    lStack_48 = 0;
    uStack_40 = 0;
    get_install_root(&lStack_50);
    lVar6 = lStack_48 + -1;
    if (lStack_48 == 0) {
      lVar6 = lVar2;
    }
    if (lVar6 != 0) {
      lVar5 = uStack_60 - 1;
      if (uStack_60 == 0) {
        lVar5 = lVar2;
      }
      uVar1 = lVar6 + lVar5 + 1;
      if (uStack_58 < uVar1) {
        lStack_68 = qvector_reserve(&lStack_68,lStack_68,uVar1,1);
      }
      *(undefined1 *)(lVar6 + lVar5 + lStack_68) = 0;
      uStack_60 = uVar1;
      func_0x0001015f0de4(lStack_68 + lVar5,lStack_50,lVar6);
    }
    if (lStack_50 != 0) {
      lStack_48 = 0;
      func_0x0001003afc60();
    }
    goto code_r0x000101944710;
  case '[':
    puVar3 = &UNK_10198f3cf;
    if ((undefined *)param_4[1] != (undefined *)0x0) {
      puVar3 = (undefined *)param_4[1];
    }
    FUN_101940b50(&lStack_68,puVar3);
    goto code_r0x000101944710;
  case ']':
    if ((param_5 == (undefined8 *)0x0) || (lVar2 = param_5[1], lVar2 == 0)) {
code_r0x000101944821:
      FUN_101940b50(&lStack_68,&UNK_10198f3cf);
      goto code_r0x000101944710;
    }
    break;
  case 'b':
    FUN_101940b50(&lStack_68,param_6);
    goto code_r0x000101944710;
  case 'i':
    lVar2 = param_3;
    break;
  case 'l':
    FUN_101940b50(&lStack_68,*param_4);
    goto code_r0x000101944710;
  case 'r':
    if (param_5 == (undefined8 *)0x0) goto code_r0x000101944821;
    FUN_101940b50(&lStack_68,*param_5);
    goto code_r0x000101944710;
  }
  FUN_101940b50(&lStack_68,lVar2);
  goto code_r0x000101944710;
}

