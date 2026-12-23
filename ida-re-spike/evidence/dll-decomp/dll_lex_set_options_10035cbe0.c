// requested: lex_set_options
// resolved: lex_set_options @ 10035cbe0


undefined4 lex_set_options(longlong param_1,undefined4 param_2)

{
  undefined4 uVar1;
  
                    /* 0x35cbe0  1058  lex_set_options */
  uVar1 = *(undefined4 *)(param_1 + 0x16c);
  *(undefined4 *)(param_1 + 0x16c) = param_2;
  return uVar1;
}

