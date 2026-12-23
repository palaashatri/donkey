// requested: delete_frame_members
// resolved: delete_frame_members @ 100256a70


ulonglong delete_frame_members(undefined8 *param_1,longlong param_2,longlong param_3)

{
  undefined8 uVar1;
  char cVar2;
  int iVar3;
  int iVar4;
  ulonglong uVar5;
  longlong lVar6;
  ulonglong in_RAX;
  bool bVar7;
  undefined8 uStackX_10;
  longlong alStack_a8 [14];
  undefined8 uStack_38;
  undefined4 uStack_30;
  undefined8 uStack_28;
  undefined1 uStack_20;
  
                    /* 0x256a70  316  delete_frame_members */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (param_1 == (undefined8 *)0x0) {
    uVar5 = in_RAX & 0xffffffffffffff00;
  }
  else {
    uStackX_10 = 0;
    lVar6 = FUN_10006ac40(uVar1,*param_1);
    if ((lVar6 == -1) || (cVar2 = FUN_1000cd580(uVar1,&uStackX_10,lVar6), cVar2 == '\0')) {
      bVar7 = false;
    }
    else {
      alStack_a8[1] = 0;
      alStack_a8[2] = 0;
      alStack_a8[3] = 0;
      alStack_a8[4] = 0;
      alStack_a8[5] = 0;
      alStack_a8[6] = 0;
      alStack_a8[7] = 0;
      alStack_a8[8] = 0;
      alStack_a8[9] = 0;
      uStack_38 = 1;
      uStack_30 = 0xffffffff;
      uStack_28 = 0;
      uStack_20 = 0;
      alStack_a8[0] = param_2 * 8;
      iVar3 = func_0x0001000e1cc0(alStack_a8,uStackX_10,8);
      if (iVar3 == -1) {
        bVar7 = false;
      }
      else {
        alStack_a8[0] = param_3 * 8;
        iVar4 = func_0x0001000e1cc0(alStack_a8,uStackX_10,8);
        iVar3 = set_tinfo_property4(&uStackX_10,10,(longlong)iVar3,(longlong)iVar4,0,0);
        bVar7 = iVar3 == 0;
      }
      clear_tinfo_t(alStack_a8 + 8);
      if (alStack_a8[5] != 0) {
        alStack_a8[6] = 0;
        func_0x0001003afc60();
        alStack_a8[5] = 0;
        alStack_a8[7] = 0;
      }
      if (alStack_a8[2] != 0) {
        alStack_a8[3] = 0;
        func_0x0001003afc60();
        alStack_a8[2] = 0;
        alStack_a8[4] = 0;
      }
    }
    clear_tinfo_t(&uStackX_10);
    uVar5 = (ulonglong)bVar7;
  }
  return uVar5;
}

