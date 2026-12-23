// requested: tinfo_errstr
// resolved: tinfo_errstr @ 10028f410


undefined8 tinfo_errstr(int param_1)

{
  longlong lVar1;
  longlong lVar2;
  undefined8 uVar3;
  longlong lVar4;
  undefined *puVar5;
  undefined8 uVar6;
  undefined *puStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x28f410  1775  tinfo_errstr */
  puVar5 = (undefined *)0x0;
  puStack_28 = (undefined *)0x0;
  lStack_20 = 0;
  uStack_18 = 0;
  if (param_1 + 0x26U < 0x27) {
    lVar2 = *(longlong *)(&UNK_1019b3c80 + (longlong)param_1 * -8);
    switch(param_1) {
    case -0x21:
    case -0x1f:
    case -0x15:
    case -10:
    case -3:
      uVar6 = get_error_string(0);
      FUN_10005d220(&puStack_28,lVar2,uVar6);
      break;
    default:
      if ((lVar2 == 0) || (lVar4 = func_0x0001015f0e20(lVar2), lVar4 == 0)) {
        lStack_20 = 0;
        puVar5 = &UNK_10198c24b;
        goto code_r0x00010028f573;
      }
      lVar1 = lVar4 + 1;
      if (lVar1 != 0) {
        puVar5 = (undefined *)qvector_reserve(&puStack_28,0,lVar1,1);
        puStack_28 = puVar5;
      }
      lStack_20 = lVar1;
      func_0x0001015f0dc6(puVar5,lVar2,lVar4);
      puStack_28[lVar4] = 0;
      break;
    case -0x1e:
    case -0x14:
    case -0x11:
    case -0x10:
    case -0xf:
    case -7:
    case -6:
      uVar6 = get_error_data(0);
      FUN_10005d220(&puStack_28,lVar2,uVar6);
      break;
    case -0x12:
      uVar6 = get_error_data(1);
      uVar3 = get_error_data(0);
      FUN_10005d220(&puStack_28,lVar2,uVar3,uVar6);
    }
  }
  else {
    FUN_10002cc20(&puStack_28,&UNK_1019b4370,param_1);
  }
  if (lStack_20 == 0) {
    puVar5 = &UNK_10198c24b;
  }
  else {
    puVar5 = puStack_28;
  }
code_r0x00010028f573:
  set_error_string(3,puVar5);
  uVar6 = get_error_string(3);
  if (puStack_28 != (undefined *)0x0) {
    lStack_20 = 0;
    qfree();
  }
  return uVar6;
}

