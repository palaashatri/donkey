// requested: lex_get_token
// resolved: lex_get_token @ 10035c5b0


undefined8 lex_get_token(undefined8 *param_1,longlong param_2,undefined8 param_3)

{
  int iVar1;
  undefined8 uVar2;
  int aiStackX_8 [2];
  
                    /* 0x35c5b0  1054  lex_get_token */
  if (*(char *)(param_1 + 0x2b) != '\0') goto code_r0x00010035c60e;
  while( true ) {
    uVar2 = FUN_100359140(param_1,aiStackX_8);
    if ((aiStackX_8[0] == -1) || (aiStackX_8[0] == 0x22)) {
      *(undefined2 *)(param_2 + 0x18) = 1;
      return 0;
    }
    if (aiStackX_8[0] != 0) break;
    FUN_10035b500(param_1);
    param_1[1] = uVar2;
    *param_1 = uVar2;
    *(undefined1 *)(param_1 + 0x2b) = 1;
code_r0x00010035c60e:
    iVar1 = FUN_100359ad0(param_1,param_2,0,param_3);
    if ((param_1[8] != 0) && (iVar1 == 0)) {
      iVar1 = FUN_1003580b0(param_1,param_2);
    }
    aiStackX_8[0] = iVar1;
    if (iVar1 != 0) break;
    if (*(short *)(param_2 + 0x18) == 1) {
      *(undefined1 *)(param_1 + 0x2b) = 0;
    }
    if (*(char *)(param_1 + 0x2b) != '\0') {
      return 0;
    }
  }
  uVar2 = func_0x0001003b4090(aiStackX_8[0]);
  return uVar2;
}

