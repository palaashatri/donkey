// requested: find_text
// resolved: find_text @ 1001eddb0


undefined8
find_text(undefined8 param_1,short param_2,undefined4 param_3,undefined8 param_4,uint param_5)

{
  undefined8 *puVar1;
  int iVar2;
  undefined8 uVar3;
  undefined4 auStackX_10 [2];
  undefined4 auStackX_18 [2];
  undefined *puStack_38;
  undefined4 uStack_30;
  undefined8 uStack_28;
  undefined *puStack_20;
  int iStack_18;
  undefined8 uStack_10;
  
                    /* 0x1eddb0  470  find_text */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  iStack_18 = (int)param_2;
  puStack_20 = &UNK_10198f488;
  auStackX_18[0] = 0;
  uVar3 = *puVar1;
  puStack_38 = &UNK_10198f488;
  auStackX_10[0] = param_3;
  uStack_10 = param_1;
  if ((param_5 & 1) == 0) {
    uStack_28 = FUN_1001da070(uVar3,0x13);
    uStack_30 = 0;
  }
  else {
    uStack_28 = FUN_1001da070(uVar3,0x14);
    uStack_30 = uRam0000000101f6cc10;
  }
  iVar2 = FUN_1001eb8f0(puVar1,auStackX_18,&puStack_20,&puStack_38,auStackX_10,param_4,param_5);
  uVar3 = 0xffffffffffffffff;
  if (iVar2 == 1) {
    uVar3 = uStack_10;
  }
  return uVar3;
}

