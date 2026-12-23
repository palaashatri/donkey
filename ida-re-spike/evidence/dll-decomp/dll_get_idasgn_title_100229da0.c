// requested: get_idasgn_title
// resolved: get_idasgn_title @ 100229da0


longlong get_idasgn_title(undefined8 *param_1,longlong param_2)

{
  undefined8 uVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  char cVar4;
  longlong lVar5;
  undefined *puVar6;
  longlong lVar7;
  undefined *puStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
  if ((param_1 == (undefined8 *)0x0) || (param_2 == 0)) {
    return -1;
  }
  puStack_28 = (undefined *)0x0;
  lStack_20 = 0;
  uStack_18 = 0;
  cVar4 = FUN_100227ce0(&puStack_28,param_2);
  if (cVar4 != '\0') {
    puVar6 = &UNK_10198c24b;
    if (lStack_20 != 0) {
      puVar6 = puStack_28;
    }
    lVar5 = FUN_10039f310(puVar6);
    if (lVar5 != 0) {
      uVar1 = *param_1;
      uVar2 = param_1[1];
      uVar3 = param_1[2];
      *param_1 = *(undefined8 *)(lVar5 + 0x38);
      param_1[1] = *(undefined8 *)(lVar5 + 0x40);
      param_1[2] = *(undefined8 *)(lVar5 + 0x48);
      *(undefined8 *)(lVar5 + 0x38) = uVar1;
      *(undefined8 *)(lVar5 + 0x40) = uVar2;
      *(undefined8 *)(lVar5 + 0x48) = uVar3;
      lVar7 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar7 = 0;
      }
      free_idasgn(lVar5);
      goto code_r0x000100227f0f;
    }
  }
  lVar7 = -1;
code_r0x000100227f0f:
  if (puStack_28 != (undefined *)0x0) {
    func_0x0001003afc60(puStack_28);
  }
  return lVar7;
}

