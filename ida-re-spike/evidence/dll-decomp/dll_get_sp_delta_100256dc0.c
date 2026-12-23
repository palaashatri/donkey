// requested: get_sp_delta
// resolved: get_sp_delta @ 100256dc0


longlong get_sp_delta(longlong param_1,longlong param_2)

{
  longlong *plVar1;
  longlong lVar2;
  
                    /* 0x256dc0  786  get_sp_delta */
  plVar1 = (longlong *)FUN_100253340(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,param_2);
  if ((plVar1 == (longlong *)0x0) || (*plVar1 != param_2)) {
    return 0;
  }
  lVar2 = plVar1[1];
  if (plVar1 != *(longlong **)(param_1 + 0x48)) {
    lVar2 = lVar2 - plVar1[-1];
  }
  return lVar2;
}

