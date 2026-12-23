// requested: process_config_directive
// resolved: process_config_directive @ 1002a1bb0


void process_config_directive(undefined *param_1,int param_2)

{
  char cVar1;
  undefined8 uVar2;
  longlong lVar3;
  longlong lVar4;
  undefined *puVar5;
  char acStackX_8 [8];
  
                    /* 0x2a1bb0  1322  process_config_directive */
  if ((debug & 0x80) != 0) {
    puVar5 = &UNK_1019b7508;
    if (param_1 != (undefined *)0x0) {
      puVar5 = param_1;
    }
    FUN_10004bc80(&UNK_1019b7518,puVar5,1);
  }
  if (param_1 != (undefined *)0x0) {
    uVar2 = FUN_100316a80(0,0);
    lex_init_string(uVar2,param_1,0);
    puVar5 = &UNK_10029ff50;
    if (param_2 == 2) {
      puVar5 = &UNK_10029ff60;
    }
    lVar3 = func_0x000100317de0(uVar2);
    lVar4 = func_0x0001015f0e20(param_1);
    if (lVar4 == 0) {
      *(undefined8 *)(lVar3 + 8) = 0;
    }
    else {
      FUN_10002b4d0(lVar3,param_1,lVar4);
    }
    acStackX_8[0] = '\0';
    cVar1 = netnode_inited();
    if (cVar1 == '\0') {
      lVar3 = 0x101fddf10;
    }
    else {
      lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668) + 0x28;
    }
    do {
      cVar1 = FUN_100316d80(acStackX_8,uVar2,&UNK_1019b5650,0x77,puVar5,lVar3);
      if (cVar1 == '\0') {
        if (acStackX_8[0] == '\0') goto code_r0x0001002a1cc7;
        break;
      }
    } while (acStackX_8[0] == '\0');
    dto_copy_to_inf(lVar3 + 0x168);
code_r0x0001002a1cc7:
    FUN_100316ce0(uVar2);
  }
  return;
}

