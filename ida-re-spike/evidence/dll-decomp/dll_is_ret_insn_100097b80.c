// requested: is_ret_insn
// resolved: is_ret_insn @ 100097b80


undefined8 is_ret_insn(longlong param_1,undefined1 param_2)

{
  longlong *plVar1;
  char cVar2;
  int iVar3;
  char *pcVar4;
  char acStackX_18 [16];
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined4 uStack_18;
  undefined1 uStack_14;
  
                    /* 0x97b80  1023  is_ret_insn */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  iVar3 = FUN_10004bce0(0x23,param_1,param_2);
  if (-1 < iVar3) {
    if (iVar3 == 1) {
      return 1;
    }
    if (*(longlong *)(plVar1[2] + 0x60) != 0) {
      uStack_20 = *(undefined8 *)(param_1 + 0x10);
      uStack_28 = 0;
      uStack_18 = 0;
      uStack_14 = getinf_flag(3,0x40);
      cVar2 = FUN_10006e090(*(undefined8 *)(*plVar1 + 0x668),acStackX_18,&uStack_28);
      if (cVar2 != '\0') {
        pcVar4 = *(char **)(plVar1[2] + 0x60);
        cVar2 = *pcVar4;
        while (cVar2 != '\0') {
          if ((acStackX_18[0] == **(char **)(pcVar4 + 8)) &&
             (cVar2 = FUN_1001e8b50(plVar1,*(undefined8 *)(param_1 + 0x10),*(char **)(pcVar4 + 8),0,
                                    *pcVar4,1), cVar2 != '\0')) {
            return 1;
          }
          pcVar4 = pcVar4 + 0x10;
          cVar2 = *pcVar4;
        }
      }
    }
  }
  return 0;
}

