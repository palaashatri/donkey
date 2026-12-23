// requested: define_stkvar
// resolved: define_stkvar @ 100256950


bool define_stkvar(longlong param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4,
                  undefined8 param_5)

{
  undefined8 uVar1;
  char cVar2;
  undefined8 uVar3;
  longlong lVar4;
  
                    /* 0x256950  275  define_stkvar */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if ((param_1 == 0) ||
     (cVar2 = FUN_100090e20(uVar1,param_1,param_2,3,0xffffffffffffffff,0xffffffffffffffff),
     cVar2 != '\0')) {
    return false;
  }
  FUN_100250e50(param_1);
  uVar3 = FUN_1002506a0(uVar1,param_1,0,0,param_3);
  lVar4 = FUN_10024fa10(uVar1,param_1,uVar3,param_2,param_4,param_5,0,0);
  return lVar4 != -1;
}

