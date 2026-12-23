// keyword: plugin  string: 0x14039a2e8
// function: 140039070
// decoded function: FUN_140039070


void FUN_140039070(longlong param_1,longlong param_2)

{
  int iVar1;
  undefined8 *puVar2;
  size_t sVar3;
  char *_Str;
  longlong lVar4;
  
  lVar4 = *(longlong *)(param_2 + 0x88);
  if ((lVar4 == 0) || (lVar4 == 2)) {
    _Str = "built-in";
    if (*(int *)(param_2 + 0x74) == 2) {
      _Str = "built-in (run plugin)";
    }
    sVar3 = strlen(_Str);
    if (sVar3 == 0) {
      *(undefined8 *)(param_1 + 8) = 0;
      return;
    }
    FUN_140025690(param_1,_Str,sVar3);
    return;
  }
  if (lVar4 == 1) {
    FUN_140025690(param_1,"current processor module",0x18);
    return;
  }
  iVar1 = *(int *)(param_2 + 0x90);
  if (iVar1 != 1) {
    if (iVar1 != 2) {
      if (iVar1 != 3) {
        return;
      }
      puVar2 = *(undefined8 **)(*(longlong *)(lVar4 + 0x10) + 0x18);
      if (puVar2 == (undefined8 *)0x0) {
        FUN_140026dc0(param_1,"processor module \"%s\"",&DAT_14038cf18);
        return;
      }
      FUN_140026dc0(param_1,"processor module \"%s\"",*puVar2);
      return;
    }
    lVar4 = *(longlong *)(lVar4 + 0x60);
  }
  FUN_140026dc0(param_1,"plugin \"%s\"",*(undefined8 *)(lVar4 + 0x30));
  return;
}

