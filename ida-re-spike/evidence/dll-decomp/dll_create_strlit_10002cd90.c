// requested: create_strlit
// resolved: create_strlit @ 10002cd90


undefined8 create_strlit(undefined8 param_1,ulonglong param_2,uint param_3)

{
  char cVar1;
  byte bVar2;
  int iVar3;
  uint uVar4;
  undefined *puVar5;
  ulonglong uVar6;
  undefined8 uStackX_10;
  undefined *puStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  undefined *puStack_40;
  longlong lStack_38;
  undefined8 uStack_30;
  
                    /* 0x2cd90  243  create_strlit */
  uVar6 = 2;
  if ((param_3 & 3) == 1) {
    uVar4 = 2;
  }
  else {
    uVar4 = 1;
    if ((param_3 & 3) == 2) {
      uVar4 = 4;
      param_3 = param_3 | 2;
    }
  }
  if ((param_2 != 0) || (param_2 = get_max_strlit_length(param_1,param_3,0), param_2 != 0)) {
    switch((param_3 & 0xff) - 4) {
    case 0:
    case 1:
    case 2:
      uVar6 = 1;
      break;
    default:
      uVar6 = 0;
      break;
    case 4:
    case 5:
    case 6:
      break;
    case 8:
    case 9:
    case 10:
      uVar6 = 4;
    }
    if ((((uVar6 < param_2) && ((param_2 - uVar6) % (ulonglong)uVar4 == 0)) &&
        (uVar4 + uVar6 <= param_2)) &&
       (cVar1 = create_data(param_1,0x50000000,param_2,(longlong)(int)param_3), cVar1 != '\0')) {
      func_0x00010007eb30(param_1,param_3);
      cVar1 = (char)(param_3 >> 0x18);
      if (cVar1 == '\0') {
        cVar1 = func_0x0001001d51e0(uVar4);
      }
      iVar3 = get_encoding_bpu(cVar1);
      if (1 < iVar3) {
        bVar2 = getinf(0x31);
        setinf(0x31,bVar2 | 8);
      }
      uVar6 = getinf(0x31);
      if (((uVar6 & 1) != 0) && (uVar4 = func_0x00010007c630(param_1,4), (uVar4 & 0xc000) != 0x4000)
         ) {
        uStackX_10 = 0x40;
        puStack_40 = (undefined *)0x0;
        lStack_38 = 0;
        uStack_30 = 0;
        FUN_10002bb70(uRam0000000101fddb40,&puStack_40,param_1,param_2,param_3,&uStackX_10,0,0,0);
        puStack_58 = (undefined *)0x0;
        lStack_50 = 0;
        uStack_48 = 0;
        puVar5 = &UNK_10198c24b;
        if (lStack_38 != 0) {
          puVar5 = puStack_40;
        }
        FUN_10002b760(&puStack_58,puVar5);
        puVar5 = &UNK_10198c24b;
        if (lStack_50 != 0) {
          puVar5 = puStack_58;
        }
        cVar1 = set_name(param_1,puVar5,0x1800);
        if ((cVar1 == '\0') && (uVar6 = func_0x00010007c630(param_1,4), (uVar6 >> 0xc & 1) != 0)) {
          func_0x000100098630(0xffffffffffffffff,param_1);
        }
        uVar6 = getinf(0x31);
        if ((uVar6 & 2) != 0) {
          func_0x000100098150(param_1);
        }
        if (puStack_58 != (undefined *)0x0) {
          lStack_50 = 0;
          func_0x0001003afc60();
          puStack_58 = (undefined *)0x0;
          uStack_48 = 0;
        }
        if (puStack_40 != (undefined *)0x0) {
          lStack_38 = 0;
          func_0x0001003afc60();
        }
      }
      return 1;
    }
  }
  return 0;
}

