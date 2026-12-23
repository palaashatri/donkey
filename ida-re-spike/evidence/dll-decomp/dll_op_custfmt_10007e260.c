// requested: op_custfmt
// resolved: op_custfmt @ 10007e260


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void op_custfmt(undefined8 param_1,uint param_2,undefined4 param_3)

{
  undefined8 uVar1;
  char cVar2;
  undefined1 auStack_68 [32];
  short sStack_48;
  undefined2 auStack_46 [11];
  ulonglong uStack_30;
  
                    /* 0x7e260  1247  op_custfmt */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uStack_30 = _DAT_101fb7140 ^ (ulonglong)auStack_68;
  if ((-1 < (int)param_2) && (param_2 < 8)) {
    FUN_1000a7090(uVar1,&sStack_48,param_1);
    cVar2 = is_attached_custom_data_format((int)sStack_48,param_3);
    if ((cVar2 != '\0') &&
       (cVar2 = FUN_100077630(uVar1,param_1,0xdddddd0dd00000,param_2), cVar2 != '\0')) {
      auStack_46[(int)param_2] = (short)param_3;
      FUN_1000a9140(uVar1,param_1,&sStack_48);
      FUN_10006c370(0x11,param_1,param_2);
    }
  }
  FUN_1015efaf0(uStack_30 ^ (ulonglong)auStack_68);
  return;
}

