// requested: backup_metadata
// resolved: backup_metadata @ 10037fc40


ulonglong backup_metadata(void)

{
  undefined1 *puVar1;
  byte bVar2;
  longlong lVar3;
  ulonglong uVar4;
  undefined8 uVar5;
  undefined8 *puVar6;
  ulonglong uVar7;
  undefined1 *puStack_68;
  ulonglong uStack_60;
  ulonglong uStack_58;
  longlong alStack_50 [3];
  undefined4 uStack_38;
  undefined *puStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  
                    /* 0x37fc40  84  backup_metadata */
  puStack_30 = &UNK_10037fc49;
  puVar6 = (undefined8 *)get_func();
  uVar4 = 0;
  if (puVar6 != (undefined8 *)0x0) {
    puStack_68 = (undefined1 *)0x0;
    uStack_60 = 0;
    uStack_58 = 0;
    alStack_50[0] = 0;
    alStack_50[1] = 0;
    alStack_50[2] = 0;
    uStack_38 = 0;
    puStack_30 = (undefined *)0x0;
    uStack_28 = 0;
    uStack_20 = 0;
    lVar3 = calc_func_metadata(0,alStack_50,puVar6,0);
    uVar4 = 0;
    if (lVar3 != 0) {
      puStack_68 = (undefined1 *)0x0;
      uStack_60 = 0;
      uStack_58 = 0;
      uVar4 = FUN_1003905e0(alStack_50,&puStack_68,6);
      if (uStack_60 != 0) {
        if (uStack_58 < uStack_60 + 1) {
          puStack_68 = (undefined1 *)qvector_reserve(&puStack_68,puStack_68,uStack_60 + 1,1);
        }
        puVar1 = puStack_68;
        uVar4 = func_0x0001015f0dc6(puStack_68 + 1,puStack_68,uStack_60);
        *puVar1 = 6;
        uVar7 = uStack_60 + 1;
        uStack_60 = uVar7;
        if (uVar7 < 0x400001) {
          uVar5 = ea2node(*puVar6);
          bVar2 = netnode_setblob(uVar5,puStack_68,uVar7,0x109000,0x53);
          if (puStack_68 != (undefined1 *)0x0) {
            uStack_60 = 0;
            func_0x0001003afc60();
            puStack_68 = (undefined1 *)0x0;
            uStack_58 = 0;
          }
          if (puStack_30 != (undefined *)0x0) {
            uStack_28 = 0;
            func_0x0001003afc60();
            puStack_30 = (undefined *)0x0;
            uStack_20 = 0;
          }
          if (alStack_50[0] != 0) {
            alStack_50[1] = 0;
            func_0x0001003afc60();
          }
          return (ulonglong)bVar2;
        }
      }
      if (puStack_68 != (undefined1 *)0x0) {
        uStack_60 = 0;
        uVar4 = func_0x0001003afc60();
      }
    }
    if (puStack_30 != (undefined *)0x0) {
      uStack_28 = 0;
      uVar4 = func_0x0001003afc60();
      puStack_30 = (undefined *)0x0;
      uStack_20 = 0;
    }
    if (alStack_50[0] != 0) {
      alStack_50[1] = 0;
      uVar4 = func_0x0001003afc60();
    }
  }
  return uVar4 & 0xffffffffffffff00;
}

