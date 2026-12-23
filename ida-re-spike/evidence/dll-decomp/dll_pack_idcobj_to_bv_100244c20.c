// requested: pack_idcobj_to_bv
// resolved: pack_idcobj_to_bv @ 100244c20


undefined4
pack_idcobj_to_bv(undefined8 param_1,undefined8 param_2,longlong param_3,int *param_4,uint param_5)

{
  int iVar1;
  undefined4 uVar2;
  undefined *puStack_68;
  undefined8 uStack_60;
  undefined1 uStack_58;
  int *piStack_50;
  longlong lStack_48;
  undefined *puStack_40;
  undefined8 uStack_38;
  undefined8 uStack_30;
  undefined **ppuStack_28;
  uint uStack_20;
  undefined8 uStack_18;
  undefined4 uStack_10;
  
                    /* 0x244c20  1264  pack_idcobj_to_bv */
  if (param_3 == 0) {
    return 3;
  }
  uVar2 = 0;
  piStack_50 = (int *)0x0;
  if (param_4 == (int *)0x0) {
    iVar1 = *(int *)(param_3 + 8);
  }
  else {
    piStack_50 = param_4;
    if (*param_4 != -1) {
      piStack_50 = (int *)0x0;
    }
    iVar1 = 0;
    if (*param_4 != -1) {
      iVar1 = *param_4;
    }
  }
  uStack_60 = *(undefined8 *)(param_3 + 8);
  uStack_58 = piStack_50 != (int *)0x0;
  puStack_68 = &UNK_1019b0fe8;
  uStack_38 = 0;
  uStack_30 = 0;
  ppuStack_28 = &puStack_68;
  uStack_20 = param_5 | 1;
  uStack_18 = uRam0000000101fddb40;
  uStack_10 = 0;
  puStack_40 = &UNK_1019b0f80;
  lStack_48 = param_3;
  iVar1 = FUN_10023fcf0(&puStack_40,param_1,param_2,(longlong)iVar1,0);
  if (iVar1 != 0) {
    uVar2 = func_0x0001003b4090(uStack_10);
  }
  return uVar2;
}

