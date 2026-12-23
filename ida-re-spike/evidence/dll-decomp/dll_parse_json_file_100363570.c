// requested: parse_json_file
// resolved: parse_json_file @ 100363570


int parse_json_file(undefined8 param_1,undefined8 param_2,longlong param_3)

{
  int iVar1;
  undefined8 uVar2;
  undefined *puVar3;
  undefined8 uVar4;
  undefined *puVar5;
  undefined4 auStackX_20 [2];
  undefined8 auStack_28 [2];
  
                    /* 0x363570  1278  parse_json_file */
  uVar2 = create_lexer(&UNK_1019c14d0,3,0,0);
  iVar1 = lex_init_file(uVar2,param_2);
  if (iVar1 == 0) {
    iVar1 = parse_json(param_1,uVar2,0);
    if (iVar1 == 0) goto code_r0x00010036361f;
  }
  if (param_3 != 0) {
    puVar3 = (undefined *)lex_get_file_line(uVar2,auStackX_20,auStack_28,0);
    puVar5 = &UNK_1019c18a0;
    if (puVar3 != (undefined *)0x0) {
      puVar5 = puVar3;
    }
    uVar4 = qstrerror(iVar1);
    FUN_10002cc20(param_3,&UNK_1019c18b0,puVar5,auStackX_20[0],uVar4,auStack_28[0]);
  }
code_r0x00010036361f:
  destroy_lexer(uVar2);
  return iVar1;
}

