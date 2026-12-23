// requested: gen_gdl
// resolved: gen_gdl @ 10024b930


void gen_gdl(longlong param_1,undefined8 param_2)

{
  longlong lVar1;
  longlong lVar2;
  
                    /* 0x24b930  517  gen_gdl */
  if (param_1 != 0) {
    lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x638);
    lVar2 = fopenWT(param_2);
    if (lVar2 == 0) {
      FUN_10004c210(&UNK_1019b1240,param_2);
    }
    else {
      FUN_1002489e0(param_1,lVar2);
      qfclose(lVar2);
      FUN_1002473c0(lVar1 + 0x410);
    }
  }
  return;
}

