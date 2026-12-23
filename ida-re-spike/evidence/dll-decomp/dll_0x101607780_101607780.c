// requested: 0x101607780
// resolved: FUN_101607780 @ 101607780


longlong FUN_101607780(longlong param_1,int param_2,undefined2 param_3)

{
  short sVar1;
  code *pcVar2;
  longlong lVar3;
  
  if (-1 < param_2) {
    sVar1 = *(short *)(**(longlong **)(param_1 + 8) + 4);
    if (((ulonglong)(longlong)param_2 < (ulonglong)(longlong)sVar1) ||
       ((longlong)param_2 == (longlong)sVar1)) {
      *(int *)(param_1 + 0x18) = param_2;
      *(undefined1 *)(param_1 + 0x1c) = 0;
      *(undefined2 *)(param_1 + 0x1e) = param_3;
      return (ulonglong)(uint7)(int7)(char)((ushort)sVar1 >> 8) << 8;
    }
  }
  if (under_debugger == '\0') {
    interr(0x343);
    pcVar2 = (code *)swi(3);
    lVar3 = (*pcVar2)();
    return lVar3;
  }
  pcVar2 = (code *)swi(3);
  lVar3 = (*pcVar2)();
  return lVar3;
}

