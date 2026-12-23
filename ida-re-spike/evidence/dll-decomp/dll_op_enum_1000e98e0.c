// requested: op_enum
// resolved: op_enum @ 1000e98e0


undefined8 op_enum(longlong param_1,uint param_2,longlong param_3,byte param_4)

{
  undefined8 *puVar1;
  char cVar2;
  uint uVar3;
  longlong alStackX_18 [2];
  undefined8 auStack_28 [2];
  
                    /* 0xe98e0  1248  op_enum */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if ((param_3 == -1) ||
     (cVar2 = FUN_100077630(puVar1,param_1,0x88888808800000,param_2), cVar2 == '\0')) {
    return 0;
  }
  auStack_28[0] = FUN_10006ac40(puVar1,param_1);
  alStackX_18[0] = FUN_10006ac40(puVar1,param_3);
  alStackX_18[0] = alStackX_18[0] + ((ulonglong)param_4 << 0x38) + 1;
  uVar3 = param_2 & 0xf;
  if (((uVar3 != 0) && ((uVar3 == 1 || (uVar3 != 0xf)))) ||
     (func_0x0001003639d0(auStack_28,*puVar1,0xb,alStackX_18,8,0x41), uVar3 != 0)) {
    func_0x0001003639d0(auStack_28,*puVar1,0xc,alStackX_18,8,0x41);
  }
  cVar2 = FUN_100070980(puVar1,param_1);
  if (cVar2 != '\0') {
    FUN_1000edaf0(puVar1,param_1,param_1 + 1,0x28);
  }
  FUN_10006c370(0x11,param_1,param_2);
  return 1;
}

