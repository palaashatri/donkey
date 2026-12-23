// requested: get_last_hidden_range
// resolved: get_last_hidden_range @ 10007c840


/* WARNING: Removing unreachable block (ram,0x00010013b306) */
/* WARNING: Removing unreachable block (ram,0x00010013b329) */
/* WARNING: Removing unreachable block (ram,0x00010013b335) */

undefined8 get_last_hidden_range(void)

{
  longlong lVar1;
  undefined8 uVar2;
  longlong lVar3;
  int iVar4;
  
                    /* 0x7c840  674  get_last_hidden_range */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lVar3 = lVar1 + 0x498;
  if (*(longlong *)(lVar1 + 0x4b8) == 0) {
    return 0;
  }
  iVar4 = *(int *)(*(longlong *)(lVar1 + 0x4b8) + 8);
  if (iVar4 != 0) {
    iVar4 = iVar4 + -1;
    func_0x00010006fac0(lVar3,iVar4);
    if (iVar4 != -1) {
      uVar2 = func_0x00010006fac0(lVar3,iVar4);
      FUN_10013bf70(*(longlong *)(lVar1 + 0x4b8) + 0x40,lVar3,uVar2);
      return uVar2;
    }
  }
  return 0;
}

