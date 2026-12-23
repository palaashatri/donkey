// requested: basic_parser_parse
// resolved: basic_parser_parse @ 10035de70


ulonglong basic_parser_parse(undefined8 *param_1,int param_2)

{
  short sVar1;
  short *psVar2;
  ulonglong uVar3;
  undefined *puVar4;
  int iVar5;
  short *psVar6;
  
  psVar2 = *(short **)(param_1[1] + (longlong)param_2 * 8);
  sVar1 = *psVar2;
                    /* 0x35de70  88  basic_parser_parse */
  psVar6 = psVar2;
  while (sVar1 != -1) {
    if (sVar1 == 0) {
code_r0x00010035ddb4:
      if ((psVar6[1] != -1) && (uVar3 = FUN_10035dd50(param_1,(int)psVar6[1]), (char)uVar3 == '\0'))
      goto code_r0x00010035de42;
      if (*(byte *)((longlong)psVar6 + 5) != 0xff) {
        uVar3 = (**(code **)(param_1[2] + (ulonglong)*(byte *)((longlong)psVar6 + 5) * 8))(param_1);
        if ((int)uVar3 == 0x5e3) {
          *(undefined1 *)(param_1 + 3) = 1;
          psVar6 = psVar6 + 3;
          goto code_r0x00010035de08;
        }
        if ((int)uVar3 != 0) goto code_r0x00010035de42;
      }
      uVar3 = (ulonglong)*(byte *)(psVar6 + 2);
      if (*(byte *)(psVar6 + 2) == 0xff) goto code_r0x00010035de54;
      psVar6 = psVar2 + uVar3 * 3;
    }
    else {
      if (*(char *)(param_1 + 3) == '\0') {
        uVar3 = (*(code *)*param_1)(param_1);
        if ((int)uVar3 != 0) goto code_r0x00010035de42;
        *(undefined1 *)(param_1 + 3) = 1;
      }
      if ((int)*psVar6 == (uint)*(ushort *)(param_1 + 7)) {
        *(undefined1 *)(param_1 + 3) = 0;
        goto code_r0x00010035ddb4;
      }
      psVar6 = psVar6 + 3;
    }
code_r0x00010035de08:
    sVar1 = *psVar6;
  }
  iVar5 = (int)psVar6[1];
  uVar3 = 0xffff;
  if (iVar5 == 0) {
code_r0x00010035de54:
    return CONCAT71((int7)(uVar3 >> 8),1);
  }
  if (iVar5 == 0x43) {
    puVar4 = &UNK_10198c24b;
    if (param_1[5] != 0) {
      puVar4 = (undefined *)param_1[4];
    }
    set_error_string(0,puVar4);
  }
  uVar3 = func_0x0001003b4090(iVar5);
code_r0x00010035de42:
  return uVar3 & 0xffffffffffffff00;
}

