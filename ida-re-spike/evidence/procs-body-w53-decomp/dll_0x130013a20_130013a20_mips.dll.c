// requested: 0x130013a20
// resolved: FUN_130013a20 @ 130013a20


undefined8
FUN_130013a20(longlong param_1,undefined8 param_2,int param_3,code *param_4,undefined8 param_5)

{
  char *pcVar1;
  longlong lVar2;
  char *pcVar3;
  
  if (param_3 < 0x41) {
    pcVar1 = *(char **)(*(longlong *)(*(longlong *)(param_1 + 0x10) + 0x38) + (longlong)param_3 * 8)
    ;
    pcVar3 = pcVar1 + 1;
    if (*pcVar1 != '$') {
      pcVar3 = pcVar1;
    }
    if ((pcVar3 != (char *)0x0) && (param_3 < 0x20)) {
      lVar2 = (*param_4)(pcVar3,param_5);
      return *(undefined8 *)(lVar2 + 8);
    }
  }
  FUN_13001aa80(&UNK_130034c80,param_3);
  return 0;
}

