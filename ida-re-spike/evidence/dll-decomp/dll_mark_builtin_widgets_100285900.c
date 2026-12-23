// requested: mark_builtin_widgets
// resolved: mark_builtin_widgets @ 100285900


void mark_builtin_widgets(ulonglong *param_1,char param_2)

{
  longlong lVar1;
  ulonglong uVar2;
  
                    /* 0x285900  1118  mark_builtin_widgets */
  uVar2 = param_1[1];
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x688);
  if (param_2 == '\0') {
    uVar2 = param_1[1];
    *(ulonglong *)(lVar1 + 0x20) = ~*param_1 & *(ulonglong *)(lVar1 + 0x20);
    *(ulonglong *)(lVar1 + 0x28) = ~uVar2 & *(ulonglong *)(lVar1 + 0x28);
    return;
  }
  *(ulonglong *)(lVar1 + 0x20) = *(ulonglong *)(lVar1 + 0x20) | *param_1;
  *(ulonglong *)(lVar1 + 0x28) = *(ulonglong *)(lVar1 + 0x28) | uVar2;
  return;
}

