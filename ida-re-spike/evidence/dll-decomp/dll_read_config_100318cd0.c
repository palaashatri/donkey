// requested: read_config
// resolved: read_config @ 100318cd0


ulonglong read_config(longlong param_1,int param_2,undefined8 param_3,undefined8 param_4,
                     undefined8 param_5,undefined8 param_6,undefined8 param_7)

{
  char cVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  longlong lVar5;
  undefined8 uVar6;
  ulonglong uVar7;
  byte bVar8;
  byte abStackX_10 [8];
  
                    /* 0x318cd0  1493  read_config */
  if (param_2 != 0) {
    uVar7 = FUN_100317850();
    return uVar7;
  }
  abStackX_10[0] = 0;
  lVar3 = FUN_100316a80(param_6,param_7);
  lVar4 = func_0x000100357e20(lVar3);
  if ((param_1 == 0) || (lVar5 = func_0x0001015f0e20(param_1), lVar5 == 0)) {
    *(undefined8 *)(lVar4 + 8) = 0;
  }
  else {
    FUN_10002b4d0(lVar4,param_1,lVar5);
  }
  iVar2 = lex_init_string(lVar3,param_1,0);
  if (iVar2 == 0) {
    do {
      cVar1 = FUN_100316d80(abStackX_10,lVar3,param_3,param_4,param_5,0);
      bVar8 = abStackX_10[0];
      if (cVar1 == '\0') break;
    } while (abStackX_10[0] == 0);
  }
  else {
    uVar6 = qstrerror(iVar2);
    FUN_100318430(lVar3,&UNK_10198f5c4,uVar6);
    bVar8 = 0;
  }
  if (lVar3 != 0) {
    FUN_100316ce0(lVar3);
  }
  return (ulonglong)bVar8;
}

