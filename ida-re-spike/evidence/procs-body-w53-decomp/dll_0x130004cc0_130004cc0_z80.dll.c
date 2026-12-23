// requested: 0x130004cc0
// resolved: FUN_130004cc0 @ 130004cc0


void FUN_130004cc0(longlong param_1,longlong *param_2,undefined8 param_3,undefined8 param_4)

{
  undefined8 uVar1;
  longlong lVar2;
  undefined8 uStackX_18;
  undefined8 uStackX_20;
  longlong alStack_28 [4];
  
  if (*(longlong *)(*(longlong *)(param_1 + 0x18) + 0x28) == 0) {
    uStackX_18 = param_3;
    uStackX_20 = param_4;
    (**(code **)(*param_2 + 0xa8))(param_2,&UNK_13000bd04,&UNK_13000bdb8,&uStackX_18);
    return;
  }
  (**(code **)(*param_2 + 0x98))();
  (**(code **)(*param_2 + 0x30))(param_2,*(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x28),0x1b)
  ;
  alStack_28[0] = 0;
  alStack_28[1] = 0;
  alStack_28[2] = 0;
  uVar1 = func_0x0001300072ae(0x10);
  lVar2 = func_0x0001300072de(alStack_28,uVar1,3,0);
  if (0 < lVar2) {
    if ((*(byte *)(*(longlong *)(param_1 + 0x18) + 4) & 1) != 0) {
      (**(code **)(*param_2 + 0x58))(param_2,0x20);
      (**(code **)(*param_2 + 0x30))
                (param_2,*(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x30),0);
    }
    (**(code **)(*param_2 + 0x58))(param_2,0x20);
    (**(code **)(*param_2 + 0x30))(param_2,alStack_28[0],0);
  }
  (**(code **)(*param_2 + 0x78))(param_2,0xffff);
  if (alStack_28[0] != 0) {
    alStack_28[1] = 0;
    func_0x00013000729c();
  }
  return;
}

