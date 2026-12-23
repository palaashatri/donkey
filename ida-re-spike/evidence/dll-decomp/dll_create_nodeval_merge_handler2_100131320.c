// requested: create_nodeval_merge_handler2
// resolved: create_nodeval_merge_handler2 @ 100131320


longlong create_nodeval_merge_handler2
                   (undefined8 *param_1,undefined8 param_2,undefined4 param_3,longlong param_4,
                   undefined1 param_5,uint param_6,longlong param_7,char param_8)

{
  char cVar1;
  longlong lVar2;
  uint uVar3;
  
                    /* 0x131320  233  create_nodeval_merge_handler2 */
  if ((param_8 != '\0') && (param_4 != 0)) {
    cVar1 = (**(code **)(*(longlong *)*param_1 + 8))((longlong *)*param_1,param_4);
    if (cVar1 == '\0') {
      return 0;
    }
  }
  uVar3 = param_6 | 0x4000;
  if (param_7 != 0) {
    uVar3 = param_6;
  }
  lVar2 = FUN_10012e240(param_1,param_2,uVar3);
  *(undefined4 *)(lVar2 + 0x90) = param_3;
  FUN_100127f40(lVar2,param_3,param_4,param_5,uVar3,param_7);
  return lVar2;
}

