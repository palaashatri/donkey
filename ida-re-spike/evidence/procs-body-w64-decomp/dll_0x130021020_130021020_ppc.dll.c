// requested: 0x130021020
// resolved: FUN_130021020 @ 130021020


void FUN_130021020(longlong *param_1)

{
  bool bVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  longlong lVar4;
  
  (**(code **)(*param_1 + 0x120))();
  bVar1 = false;
  if ((*(char *)((longlong)param_1 + 0x109) != '\0') &&
     ((*(byte *)((longlong)param_1 + 0x10c) & 8) != 0)) {
    (**(code **)(*param_1 + 0x128))(param_1,0);
    bVar1 = true;
  }
  if ((*(char *)((longlong)param_1 + 0x131) != '\0') &&
     ((*(byte *)((longlong)param_1 + 0x134) & 8) != 0)) {
    if (bVar1) {
      (**(code **)(*param_1 + 0x18))(param_1,0x2c);
      (**(code **)(*param_1 + 0x58))(param_1,0x20);
    }
    (**(code **)(*param_1 + 0x128))(param_1,1);
    bVar1 = true;
  }
  if ((*(char *)((longlong)param_1 + 0x159) != '\0') &&
     ((*(byte *)((longlong)param_1 + 0x15c) & 8) != 0)) {
    if (bVar1) {
      (**(code **)(*param_1 + 0x18))(param_1,0x2c);
      (**(code **)(*param_1 + 0x58))(param_1,0x20);
    }
    (**(code **)(*param_1 + 0x128))(param_1,2);
    bVar1 = true;
  }
  if ((*(char *)((longlong)param_1 + 0x181) != '\0') &&
     ((*(byte *)((longlong)param_1 + 0x184) & 8) != 0)) {
    if (bVar1) {
      (**(code **)(*param_1 + 0x18))(param_1,0x2c);
      (**(code **)(*param_1 + 0x58))(param_1,0x20);
    }
    (**(code **)(*param_1 + 0x128))(param_1,3);
    bVar1 = true;
  }
  if ((*(char *)((longlong)param_1 + 0x1a9) != '\0') &&
     ((*(byte *)((longlong)param_1 + 0x1ac) & 8) != 0)) {
    if (bVar1) {
      (**(code **)(*param_1 + 0x18))(param_1,0x2c);
      (**(code **)(*param_1 + 0x58))(param_1,0x20);
    }
    (**(code **)(*param_1 + 0x128))(param_1,4);
    bVar1 = true;
  }
  if ((*(char *)((longlong)param_1 + 0x1d1) != '\0') &&
     ((*(byte *)((longlong)param_1 + 0x1d4) & 8) != 0)) {
    if (bVar1) {
      (**(code **)(*param_1 + 0x18))(param_1,0x2c);
      (**(code **)(*param_1 + 0x58))(param_1,0x20);
    }
    (**(code **)(*param_1 + 0x128))(param_1,5);
  }
  (**(code **)(*param_1 + 0x138))(param_1);
  uVar2 = netnode_altval(*(undefined8 *)(param_1[0x4d] + 0x78),param_1[0x1e],0x341);
  if (uVar2 == 0xffffffffffffffff) {
    if ((*(uint *)((longlong)param_1 + 0xfc) & 0x200) != 0) {
      (**(code **)(*param_1 + 0x170))(param_1);
    }
  }
  else {
    uVar3 = get_flags_ex(uVar2,4);
    if ((uVar3 & 0xc000) == 0) {
      (**(code **)(*param_1 + 0x58))(param_1,0x20);
      (**(code **)(*param_1 + 0x30))(param_1,*(undefined8 *)(param_1[0x4f] + 0x30),4);
      (**(code **)(*param_1 + 0x58))(param_1,0x20);
      lVar4 = FUN_1300235f0(param_1[0x4d],uVar2);
      if ((lVar4 == 0) || (*(ulonglong *)(lVar4 + 0x10) < 2)) {
        (**(code **)(*param_1 + 0x68))(param_1,uVar2,0x10);
      }
      else {
        (**(code **)(*param_1 + 0x30))(param_1,*(undefined8 *)(lVar4 + 8),0);
      }
    }
    else {
      param_1[0x13] = uVar2;
    }
  }
  lVar4 = param_1[10];
  if (lVar4 != 0) {
    (**(code **)(*param_1 + 0x58))(param_1,0x20);
    (**(code **)(*param_1 + 0x30))(param_1,*(undefined8 *)(param_1[0x4f] + 0x30),4);
    (**(code **)(*param_1 + 0x58))(param_1,0x20);
    (**(code **)(*param_1 + 0x30))(param_1,lVar4,4);
    if (*(longlong *)(param_1[0x4f] + 0x150) != 0) {
      (**(code **)(*param_1 + 0x58))(param_1,0x20);
      (**(code **)(*param_1 + 0x30))(param_1,*(undefined8 *)(param_1[0x4f] + 0x150),4);
    }
  }
                    /* WARNING: Could not recover jumptable at 0x000130021300. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(*param_1 + 0x78))(param_1,0xffffffff);
  return;
}

