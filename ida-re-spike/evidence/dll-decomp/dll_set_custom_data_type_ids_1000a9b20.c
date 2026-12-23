// requested: set_custom_data_type_ids
// resolved: set_custom_data_type_ids @ 1000a9b20


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_custom_data_type_ids(undefined8 param_1,longlong param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  undefined1 auStack_68 [32];
  undefined8 uStack_48;
  undefined4 uStack_40;
  undefined8 uStack_38;
  undefined1 auStack_30 [32];
  ulonglong uStack_10;
  
                    /* 0xa9b20  1612  set_custom_data_type_ids */
  if (param_2 != 0) {
    uStack_10 = _DAT_101fb7140 ^ (ulonglong)auStack_68;
    puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
    uVar2 = FUN_1000a83b0(auStack_30,0x1a,param_2);
    uStack_38 = FUN_10006ac40(puVar1,param_1);
    uStack_40 = 0x53;
    uStack_48 = uVar2;
    func_0x0001003639d0(&uStack_38,*puVar1,0x1c,auStack_30);
    FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_68);
  }
  return;
}

