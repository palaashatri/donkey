// requested: range_t_print
// resolved: range_t_print @ 1003c46c0


longlong range_t_print(undefined8 *param_1,undefined8 param_2,undefined8 param_3)

{
  int iVar1;
  undefined8 *puVar2;
  undefined8 uVar3;
  undefined *puVar4;
  undefined *puVar5;
  undefined8 uVar6;
  undefined1 auStackX_8 [8];
  longlong alStack_48 [4];
  undefined8 uStack_28;
  
                    /* 0x3c46c0  1473  range_t_print */
  if (param_1 == (undefined8 *)0x0) {
    uVar3 = 0xffffffffffffffff;
    uVar6 = 0xffffffffffffffff;
  }
  else {
    uVar3 = *param_1;
    uVar6 = param_1[1];
  }
  puVar2 = (undefined8 *)FUN_1003c3a90(auStackX_8,alStack_48 + 3,uVar6);
  puVar5 = &UNK_10198c24b;
  puVar4 = &UNK_10198c24b;
  if (puVar2[1] != 0) {
    puVar4 = (undefined *)*puVar2;
  }
  puVar2 = (undefined8 *)FUN_1003c3a90(auStackX_8,alStack_48,uVar3);
  if (puVar2[1] != 0) {
    puVar5 = (undefined *)*puVar2;
  }
  iVar1 = qsnprintf(param_2,param_3,&UNK_1019b7864,puVar5,puVar4);
  if (alStack_48[0] != 0) {
    alStack_48[1] = 0;
    qfree();
    alStack_48[0] = 0;
    alStack_48[2] = 0;
  }
  if (alStack_48[3] != 0) {
    uStack_28 = 0;
    qfree();
  }
  return (longlong)iVar1;
}

