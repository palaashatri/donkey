// requested: str2reg
// resolved: str2reg @ 10022a150


int str2reg(char *param_1)

{
  longlong lVar1;
  int iVar2;
  int iVar3;
  longlong lVar4;
  longlong lVar5;
  
                    /* 0x22a150  1748  str2reg */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if ((param_1 != (char *)0x0) && (*param_1 != '\0')) {
    iVar2 = FUN_10004bce0(0x34,param_1);
    if (0 < iVar2) {
      return iVar2 + -1;
    }
    lVar4 = *(longlong *)(lVar1 + 0x10);
    iVar2 = 0;
    if (0 < *(int *)(lVar4 + 0x40)) {
      lVar5 = 0;
      do {
        iVar3 = _stricmp(param_1,*(undefined8 *)(*(longlong *)(lVar4 + 0x38) + lVar5));
        if (iVar3 == 0) {
          return iVar2;
        }
        lVar4 = *(longlong *)(lVar1 + 0x10);
        iVar2 = iVar2 + 1;
        lVar5 = lVar5 + 8;
      } while (iVar2 < *(int *)(lVar4 + 0x40));
    }
  }
  return -1;
}

