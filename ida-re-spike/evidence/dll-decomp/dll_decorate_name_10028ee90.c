// requested: decorate_name
// resolved: decorate_name @ 10028ee90


undefined1
decorate_name(undefined8 param_1,undefined8 param_2,undefined1 param_3,uint param_4,
             undefined8 param_5)

{
  byte bVar1;
  ulonglong uVar2;
  longlong *plVar3;
  undefined1 uVar4;
  undefined8 in_stack_ffffffffffffffe8;
  undefined4 uVar5;
  
                    /* 0x28ee90  273  decorate_name */
  uVar5 = (undefined4)((ulonglong)in_stack_ffffffffffffffe8 >> 0x20);
  if ((param_4 < 0x200) && ((0xff < param_4 || ((param_4 & 0xffffff0f) == 0)))) {
    uVar2 = FUN_10004bce0(0x7e2,param_1,param_2,param_3,CONCAT44(uVar5,param_4),param_5);
    if (uVar2 == 0) {
      bVar1 = gen_decorate_name(param_1,param_2,param_3,param_4,param_5);
      uVar2 = (ulonglong)bVar1;
    }
    uVar4 = uVar2 == 1;
  }
  else {
    plVar3 = (longlong *)func_0x000100140b00(param_4);
    uVar4 = 0;
    if (plVar3 != (longlong *)0x0) {
      uVar4 = (**(code **)(*plVar3 + 0x40))
                        (plVar3,param_1,param_2,param_3,CONCAT44(uVar5,param_4),param_5);
    }
  }
  return uVar4;
}

