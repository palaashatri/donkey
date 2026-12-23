// requested: upload_idb
// resolved: upload_idb @ 10193ae90


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

char upload_idb(uint param_1,longlong param_2,longlong param_3,longlong param_4,longlong param_5,
               longlong param_6,longlong param_7,longlong param_8,longlong param_9,longlong param_10
               )

{
  code *pcVar1;
  char cVar2;
  undefined8 *puVar3;
  longlong lVar4;
  undefined8 *puStack_38;
  undefined8 uStack_30;
  undefined1 auStack_28 [16];
  
                    /* 0x193ae90  1842  upload_idb */
  if ((lRam0000000101ff5898 == 0) &&
     (lRam0000000101ff5898 = qmutex_create(), lRam0000000101ff5898 == 0)) {
    if (*_UNK_101e2c108 == '\0') {
      interr(0x50a);
      pcVar1 = (code *)swi(3);
      cVar2 = (*pcVar1)();
      return cVar2;
    }
    pcVar1 = (code *)swi(3);
    cVar2 = (*pcVar1)();
    return cVar2;
  }
  lVar4 = lRam0000000101ff5898;
  qmutex_lock(lRam0000000101ff5898);
  cVar2 = cRam0000000101ff5890;
  if ((param_1 & 0x40) != 0) {
    qmutex_unlock(lVar4);
    return cVar2;
  }
  qmutex_unlock(lVar4);
  if (cVar2 != '\0') {
    FUN_10004bc80(&UNK_101e26710);
    if (*_UNK_101e2c120 == '\0') {
      FUN_10005a5e0(&UNK_101e26710);
    }
    return '\0';
  }
  puVar3 = (undefined8 *)FUN_1015ef998(0xe0);
  puStack_38 = puVar3;
  if (puVar3 == (undefined8 *)0x0) {
    puVar3 = (undefined8 *)0x0;
  }
  else {
    func_0x0001015f0dcc(puVar3,0,0xe0);
    *puVar3 = 0;
    puVar3[1] = 0;
    puVar3[2] = 0;
    puVar3[3] = 0;
    puVar3[4] = 0;
    puVar3[5] = 0;
    puVar3[6] = 0;
    puVar3[7] = 0;
    puVar3[8] = 0;
    puVar3[9] = 0;
    puVar3[10] = 0;
    puVar3[0xb] = 0;
    puVar3[0xc] = 0;
    puVar3[0xd] = 0;
    puVar3[0xe] = 0;
    puVar3[0xf] = 0;
    puVar3[0x10] = 0;
    puVar3[0x11] = 0;
    puVar3[0x12] = 0;
    puVar3[0x13] = 0;
    puVar3[0x14] = 0;
    puVar3[0x15] = 0;
    puVar3[0x16] = 0;
    puVar3[0x17] = 0;
    puVar3[0x18] = 0;
    puVar3[0x19] = 0;
    puVar3[0x1a] = 0;
  }
  *(uint *)(puVar3 + 0x1b) = param_1;
  if ((param_2 == 0) || (lVar4 = func_0x0001015f0e20(param_2), lVar4 == 0)) {
    puVar3[1] = 0;
  }
  else {
    FUN_10002b4d0(puVar3,param_2,lVar4);
  }
  if ((param_3 == 0) || (lVar4 = func_0x0001015f0e20(param_3), lVar4 == 0)) {
    puVar3[4] = 0;
  }
  else {
    FUN_10002b4d0(puVar3 + 3,param_3,lVar4);
  }
  if ((param_4 == 0) || (lVar4 = func_0x0001015f0e20(param_4), lVar4 == 0)) {
    puVar3[7] = 0;
  }
  else {
    FUN_10002b4d0(puVar3 + 6,param_4,lVar4);
  }
  if ((param_5 == 0) || (lVar4 = func_0x0001015f0e20(param_5), lVar4 == 0)) {
    puVar3[10] = 0;
  }
  else {
    FUN_10002b4d0(puVar3 + 9,param_5,lVar4);
  }
  if ((param_6 == 0) || (lVar4 = func_0x0001015f0e20(param_6), lVar4 == 0)) {
    puVar3[0xd] = 0;
  }
  else {
    FUN_10002b4d0(puVar3 + 0xc,param_6,lVar4);
  }
  if ((param_7 == 0) || (lVar4 = func_0x0001015f0e20(param_7), lVar4 == 0)) {
    puVar3[0x10] = 0;
  }
  else {
    FUN_10002b4d0(puVar3 + 0xf,param_7,lVar4);
  }
  if ((param_8 == 0) || (lVar4 = func_0x0001015f0e20(param_8), lVar4 == 0)) {
    puVar3[0x13] = 0;
  }
  else {
    FUN_10002b4d0(puVar3 + 0x12,param_8,lVar4);
  }
  if ((param_9 == 0) || (lVar4 = func_0x0001015f0e20(param_9), lVar4 == 0)) {
    puVar3[0x16] = 0;
  }
  else {
    FUN_10002b4d0(puVar3 + 0x15,param_9,lVar4);
  }
  if ((param_10 == 0) || (lVar4 = func_0x0001015f0e20(param_10), lVar4 == 0)) {
    puVar3[0x19] = 0;
  }
  else {
    FUN_10002b4d0(puVar3 + 0x18,param_10,lVar4);
  }
  if (((param_1 & 0x10) == 0) || (param_6 == 0)) {
    *(uint *)(puVar3 + 0x1b) = *(uint *)(puVar3 + 0x1b) & 0xffffffef;
    cVar2 = FUN_101939770(puVar3);
  }
  else {
    qthread_create(FUN_101939cc0,puVar3);
    puStack_38 = (undefined8 *)0x1;
    uStack_30 = 0;
    FUN_1003aea00(auStack_28,&puStack_38,0x1b);
    func_0x000100285900(&puStack_38,1);
    cVar2 = '\x01';
  }
  return cVar2;
}

