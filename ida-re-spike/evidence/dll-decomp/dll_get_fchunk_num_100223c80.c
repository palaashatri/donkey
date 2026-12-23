// requested: get_fchunk_num
// resolved: get_fchunk_num @ 100223c80


longlong get_fchunk_num(ulonglong param_1)

{
  longlong *plVar1;
  longlong lVar2;
  longlong *plVar3;
  
                    /* 0x223c80  601  get_fchunk_num */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (*(longlong *)(lVar2 + 0x5a8) != 0) {
    plVar3 = (longlong *)FUN_1001ca270();
    plVar1 = *(longlong **)(lVar2 + 0x5a8);
    lVar2 = *plVar1;
    if (((plVar3 != (longlong *)(plVar1[1] * 0x10 + lVar2)) && (*(ulonglong *)*plVar3 <= param_1))
       && (param_1 < ((ulonglong *)*plVar3)[1])) {
      return (longlong)plVar3 - lVar2 >> 4;
    }
  }
  return 0xffffffff;
}

