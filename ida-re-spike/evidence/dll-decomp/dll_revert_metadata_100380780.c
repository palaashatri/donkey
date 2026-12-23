// requested: revert_metadata
// resolved: revert_metadata @ 100380780


undefined1 revert_metadata(void)

{
  longlong lVar1;
  char cVar2;
  undefined8 *puVar3;
  undefined8 uVar4;
  undefined1 *puStackX_10;
  undefined1 *puStack_78;
  ulonglong uStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  longlong alStack_48 [3];
  undefined4 uStack_30;
  longlong lStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  
                    /* 0x380780  1577  revert_metadata */
  puVar3 = (undefined8 *)get_func();
  if (puVar3 != (undefined8 *)0x0) {
    puStack_78 = (undefined1 *)0x0;
    uStack_70 = 0;
    uStack_68 = 0;
    uVar4 = ea2node(*puVar3);
    lVar1 = netnode_qgetblob(uVar4,&puStack_78,1,0x109000,0x53);
    if ((lVar1 != 0) && (1 < uStack_70)) {
      uStack_60 = 0;
      uStack_58 = 0;
      uStack_50 = 0;
      alStack_48[0] = 0;
      alStack_48[1] = 0;
      alStack_48[2] = 0;
      uStack_30 = 0;
      lStack_28 = 0;
      uStack_20 = 0;
      uStack_18 = 0;
      puStackX_10 = puStack_78 + 1;
      cVar2 = FUN_100388e40(alStack_48,&puStackX_10,puStack_78 + (uStack_70 - (longlong)puStackX_10)
                            ,*puStack_78);
      if ((cVar2 != '\0') && (puStackX_10 == puStack_78 + uStack_70)) {
        apply_metadata(*puVar3,alStack_48,0x10001);
        netnode_delblob(uVar4,0x109000,0x53);
        if (lStack_28 != 0) {
          uStack_20 = 0;
          qfree();
          lStack_28 = 0;
          uStack_18 = 0;
        }
        if (alStack_48[0] != 0) {
          alStack_48[1] = 0;
          qfree();
          alStack_48[0] = 0;
          alStack_48[2] = 0;
        }
        if (puStack_78 != (undefined1 *)0x0) {
          uStack_70 = 0;
          qfree();
        }
        return 1;
      }
      if (lStack_28 != 0) {
        uStack_20 = 0;
        qfree();
        lStack_28 = 0;
        uStack_18 = 0;
      }
      if (alStack_48[0] != 0) {
        alStack_48[1] = 0;
        qfree();
      }
    }
    if (puStack_78 != (undefined1 *)0x0) {
      uStack_70 = 0;
      qfree();
    }
  }
  return 0;
}

