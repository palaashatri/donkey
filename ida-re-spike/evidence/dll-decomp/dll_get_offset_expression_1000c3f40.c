// requested: get_offset_expression
// resolved: get_offset_expression @ 1000c3f40


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_offset_expression
               (undefined8 param_1,undefined8 param_2,undefined4 param_3,undefined8 param_4,
               undefined8 param_5,undefined4 param_6)

{
  undefined8 uVar1;
  char cVar2;
  undefined1 auStack_98 [32];
  undefined1 *puStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  undefined4 uStack_60;
  undefined1 auStack_58 [32];
  ulonglong uStack_38;
  
                    /* 0xc3f40  727  get_offset_expression */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_98;
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  cVar2 = FUN_1000c2e30(uVar1,auStack_58,param_2,param_3);
  if (cVar2 != '\0') {
    uStack_60 = param_6;
    uStack_68 = param_5;
    puStack_78 = auStack_58;
    uStack_70 = param_4;
    FUN_1000c2a00(uVar1,param_1,param_2,param_3);
  }
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_98);
  return;
}

