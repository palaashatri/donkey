// requested: tinfo_get_func_frame
// resolved: get_func_frame @ 1000e2560


undefined8 get_func_frame(undefined8 param_1,undefined8 *param_2)

{
  undefined8 uVar1;
  char cVar2;
  longlong lVar3;
  
                    /* 0xe2560  636  get_func_frame
                       0xe2560  1776  tinfo_get_func_frame */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (param_2 != (undefined8 *)0x0) {
    lVar3 = FUN_10006ac40(uVar1,*param_2);
    if (lVar3 != -1) {
      cVar2 = FUN_1000cd580(uVar1,param_1,lVar3);
      if (cVar2 != '\0') {
        return 1;
      }
    }
  }
  return 0;
}

