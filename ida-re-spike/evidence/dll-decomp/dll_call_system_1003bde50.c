// requested: call_system
// resolved: call_system @ 1003bde50


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 call_system(undefined8 param_1)

{
  char cVar1;
  longlong lVar2;
  undefined4 auStackX_8 [8];
  undefined8 uStack_58;
  undefined4 uStack_50;
  undefined8 uStack_48;
  undefined8 uStack_40;
  undefined8 uStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  undefined8 uStack_10;
  
                    /* 0x3bde50  149  call_system */
  uStack_38 = _UNK_10198f990;
  uStack_30 = _UNK_10198f998;
  uStack_18 = 0;
  uStack_10 = 0;
  uStack_58 = 0x50;
  uStack_48 = 0;
  uStack_28 = _UNK_1019a14c0;
  uStack_20 = _UNK_1019a14c8;
  uStack_50 = 0x88;
  auStackX_8[0] = 0xffffffff;
  uStack_40 = param_1;
  cVar1 = is_main_thread();
  if (cVar1 != '\0') {
    (*_callui)(5);
  }
  lVar2 = launch_process(&uStack_58,0);
  if (lVar2 != 0) {
    check_process_exit(lVar2,auStackX_8,0xffffffff);
  }
  cVar1 = is_main_thread();
  if (cVar1 != '\0') {
    (*_callui)(6);
  }
  return auStackX_8[0];
}

