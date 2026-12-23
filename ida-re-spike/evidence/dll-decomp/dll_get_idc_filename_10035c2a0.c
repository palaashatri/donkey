// requested: get_idc_filename
// resolved: get_idc_filename @ 10035c2a0


undefined8 get_idc_filename(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  char cVar3;
  undefined8 *puVar4;
  undefined8 uVar5;
  undefined8 *puVar6;
  undefined *puVar7;
  
                    /* 0x35c2a0  655  get_idc_filename */
  puVar4 = (undefined8 *)(*pcRam0000000101f6cd80)();
  uVar2 = uRam0000000101fe5a88;
  qmutex_lock(uRam0000000101fe5a88);
  puVar6 = (undefined8 *)puVar4[3];
  puVar1 = puVar6 + puVar4[4] * 3;
  while( true ) {
    if (puVar6 == puVar1) {
      if (puVar4[1] == 0) {
        get_ida_subdirs(puVar4,&UNK_1019ae35c,0);
      }
      puVar6 = (undefined8 *)*puVar4;
      puVar1 = puVar6 + puVar4[1] * 3;
      while( true ) {
        if (puVar6 == puVar1) {
          uVar5 = getsysfile(param_1,param_2,param_3,0);
          qmutex_unlock(uVar2);
          return uVar5;
        }
        puVar7 = &UNK_10198c24b;
        if (puVar6[1] != 0) {
          puVar7 = (undefined *)*puVar6;
        }
        uVar5 = qmakepath(param_1,param_2,puVar7,param_3,0);
        cVar3 = qfileexist(uVar5);
        if (cVar3 != '\0') break;
        puVar6 = puVar6 + 3;
      }
      qmutex_unlock(uVar2);
      return uVar5;
    }
    puVar7 = &UNK_10198c24b;
    if (puVar6[1] != 0) {
      puVar7 = (undefined *)*puVar6;
    }
    uVar5 = qmakepath(param_1,param_2,puVar7,param_3,0);
    cVar3 = qfileexist(uVar5);
    if (cVar3 != '\0') break;
    puVar6 = puVar6 + 3;
  }
  qmutex_unlock(uVar2);
  return uVar5;
}

