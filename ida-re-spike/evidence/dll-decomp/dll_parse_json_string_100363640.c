// requested: parse_json_string
// resolved: parse_json_string @ 100363640


int parse_json_string(undefined8 param_1,undefined8 param_2,longlong param_3,undefined *param_4)

{
  int iVar1;
  undefined8 uVar2;
  undefined *puVar3;
  undefined8 uVar4;
  undefined4 auStack_28 [2];
  undefined8 uStack_20;
  
                    /* 0x363640  1279  parse_json_string */
  uVar2 = create_lexer(&UNK_1019c14d0,3,0,0);
  iVar1 = lex_init_string(uVar2,param_2,0);
  if (iVar1 == 0) {
    iVar1 = parse_json(param_1,uVar2,0);
    if (iVar1 == 0) goto code_r0x000100363703;
  }
  if (param_3 != 0) {
    puVar3 = (undefined *)lex_get_file_line(uVar2,auStack_28,&uStack_20,0);
    if ((puVar3 == (undefined *)0x0) && (puVar3 = &UNK_1019c18a0, param_4 != (undefined *)0x0)) {
      puVar3 = param_4;
    }
    uVar4 = qstrerror(iVar1);
    FUN_10002cc20(param_3,&UNK_1019c18b0,puVar3,auStack_28[0],uVar4,uStack_20);
  }
code_r0x000100363703:
  destroy_lexer(uVar2);
  return iVar1;
}

