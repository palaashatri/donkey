// requested: 0x130001d50
// resolved: FUN_130001d50 @ 130001d50


undefined8
FUN_130001d50(longlong *param_1,undefined1 *param_2,undefined8 param_3,undefined8 param_4)

{
  byte bVar1;
  ulonglong uVar2;
  longlong lVar3;
  longlong lVar4;
  undefined8 uVar5;
  undefined *puVar6;
  undefined8 uVar7;
  
  bVar1 = param_2[1];
  uVar2 = (ulonglong)bVar1;
  if (bVar1 == 2) {
LAB_130001d80:
    uVar7 = 0x2a9;
  }
  else if (bVar1 == 4) {
    uVar7 = 0xa1;
  }
  else {
    if (bVar1 == 7) goto LAB_130001d80;
    uVar7 = 0;
  }
  if (bVar1 < 8) {
    switch(uVar2) {
    case 0:
      return (ulonglong)
             (IMAGE_DOS_HEADER_130000000.e_magic +
             (&switchD_130001da2::switchdataD_130001ff0)[uVar2]) & 0xffffffffffffff00;
    case 1:
      uVar7 = (**(code **)(*param_1 + 0x30))(param_1,&DAT_130004ef4,0x21);
      return CONCAT71((int7)((ulonglong)uVar7 >> 8),1);
    default:
      if (*(int *)((longlong)param_1 + 0xfc) != 0) {
        (**(code **)(*param_1 + 0x18))(param_1,0x130000028);
      }
      lVar3 = *(longlong *)(param_2 + 0x10);
      if (param_2[1] == '\a') {
        lVar3 = map_code_ea(param_1 + 0x1c,lVar3,*param_2);
      }
      else {
        lVar4 = calc_dataseg(param_1 + 0x1c,*param_2,0xffffffff);
        lVar3 = lVar4 * 0x10 + lVar3;
      }
      uVar5 = (**(code **)(*param_1 + 0x70))(param_1,param_2,lVar3,*(undefined8 *)(param_2 + 0x10));
      if ((char)uVar5 == '\0') {
        uVar5 = (**(code **)(*param_1 + 0x10))(param_1,param_2,uVar7);
      }
      if (*(int *)((longlong)param_1 + 0xfc) != 0) {
        uVar7 = (**(code **)(*param_1 + 0x18))(param_1,0x29);
        return CONCAT71((int7)((ulonglong)uVar7 >> 8),1);
      }
      goto LAB_130001fdc;
    case 3:
    case 6:
      break;
    case 4:
      switch(*(undefined2 *)(param_2 + 6)) {
      case 1:
      case 2:
      case 7:
      case 8:
        (**(code **)(*param_1 + 0x10))(param_1,param_2,uVar7);
        (**(code **)(*param_1 + 0x18))(param_1,0x2c);
        if ((*(short *)(param_2 + 6) == 7) ||
           (puVar6 = &DAT_130004efc, *(short *)(param_2 + 6) == 1)) {
          puVar6 = &DAT_130004ef8;
        }
        uVar7 = (**(code **)(*param_1 + 0x30))(param_1,puVar6,0x21);
        return CONCAT71((int7)((ulonglong)uVar7 >> 8),1);
      case 5:
        (**(code **)(*param_1 + 0x18))(param_1,0x130000028);
        (**(code **)(*param_1 + 0x10))(param_1,param_2,uVar7);
        (**(code **)(*param_1 + 0x18))(param_1,0x2c);
        (**(code **)(*param_1 + 0x30))(param_1,&DAT_130004ef8,0x21);
        uVar7 = (**(code **)(*param_1 + 0x18))(param_1,0x29);
        return CONCAT71((int7)((ulonglong)uVar7 >> 8),1);
      case 6:
        (**(code **)(*param_1 + 0x18))(param_1,0x130000028);
        (**(code **)(*param_1 + 0x10))(param_1,param_2,uVar7);
        (**(code **)(*param_1 + 0x18))(param_1,0x29);
        (**(code **)(*param_1 + 0x18))(param_1,0x2c);
        uVar7 = (**(code **)(*param_1 + 0x30))(param_1,&DAT_130004efc,0x21);
        return CONCAT71((int7)((ulonglong)uVar7 >> 8),1);
      }
      break;
    case 5:
      (**(code **)(*param_1 + 0x18))(param_1,0x130000023);
      uVar7 = (**(code **)(*param_1 + 0x10))(param_1,param_2,uVar7);
      return CONCAT71((int7)((ulonglong)uVar7 >> 8),1);
    }
  }
  uVar5 = FUN_130001820("out: %a: bad optype %d",param_1[0x1e],uVar2,param_4);
LAB_130001fdc:
  return CONCAT71((int7)((ulonglong)uVar5 >> 8),1);
}

