// requested: choose_ioport_device2
// resolved: choose_ioport_device2 @ 10193e680


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void choose_ioport_device2(undefined8 *param_1,undefined8 param_2,undefined8 param_3)

{
  undefined8 uVar1;
  int iVar2;
  longlong lVar3;
  ulonglong uVar4;
  undefined *puVar5;
  undefined1 auStack_158 [32];
  undefined1 auStack_138 [184];
  longlong lStack_80;
  ulonglong uStack_78;
  undefined8 uStack_68;
  longlong lStack_60;
  char cStack_2f;
  ulonglong uStack_28;
  
                    /* 0x193e680  167  choose_ioport_device2 */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_158;
  lVar3 = get_current_config();
  uVar4 = *(ulonglong *)(lVar3 + 0x30);
  if (uVar4 < 2) {
    FUN_10193d4a0(auStack_138,param_2,param_3);
    if (uStack_78 == 0) {
      FUN_10002b4d0(param_1,&UNK_10199c7b8,4);
    }
    else if ((uStack_78 == 1) && (cStack_2f != '\0')) {
      FUN_100049100(param_1,lStack_80);
    }
    else {
      if (((ulonglong)param_1[1] < 2) && (param_1 != &uStack_68)) {
        lVar3 = lStack_60 + -1;
        if (lStack_60 == 0) {
          lVar3 = 0;
        }
        if (lVar3 == 0) {
          param_1[1] = 0;
        }
        else {
          FUN_10002b4d0(param_1,uStack_68);
        }
      }
      puVar5 = &UNK_10198c24b;
      if (param_1[1] != 0) {
        puVar5 = (undefined *)*param_1;
      }
      uVar4 = (*_callui)(0x10,0,auStack_138,puVar5);
      if ((-1 < (longlong)uVar4) && (uVar4 < uStack_78)) {
        FUN_100049100(param_1,lStack_80 + uVar4 * 0x18);
      }
    }
    FUN_10193d680(auStack_138);
  }
  else {
    uVar1 = *(undefined8 *)(lVar3 + 0x28);
    iVar2 = func_0x0001015f0e32(uVar1,&UNK_10199c7b8);
    if ((iVar2 != 0) && (param_1 != (undefined8 *)(lVar3 + 0x28))) {
      if (uVar4 == 1) {
        param_1[1] = 0;
      }
      else {
        FUN_10002b4d0(param_1,uVar1);
      }
    }
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_158);
  return;
}

