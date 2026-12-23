// requested: get_hidden_range_num
// resolved: get_hidden_range_num @ 10007c740


longlong get_hidden_range_num(ulonglong param_1)

{
  longlong lVar1;
  longlong *plVar2;
  longlong *plVar3;
  
                    /* 0x7c740  644  get_hidden_range_num */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (*(longlong *)(lVar1 + 0x4b8) != 0) {
    plVar3 = (longlong *)FUN_1001ca270();
    plVar2 = *(longlong **)(lVar1 + 0x4b8);
    lVar1 = *plVar2;
    if (((plVar3 != (longlong *)(plVar2[1] * 0x10 + lVar1)) && (*(ulonglong *)*plVar3 <= param_1))
       && (param_1 < ((ulonglong *)*plVar3)[1])) {
      return (longlong)plVar3 - lVar1 >> 4;
    }
  }
  return 0xffffffff;
}

