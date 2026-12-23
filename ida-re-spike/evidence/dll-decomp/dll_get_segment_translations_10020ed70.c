// requested: get_segment_translations
// resolved: get_segment_translations @ 10020ed70


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_segment_translations(longlong *param_1,undefined8 param_2)

{
  char cVar1;
  undefined8 uVar2;
  longlong lVar3;
  ulonglong uVar4;
  undefined1 auStack_268 [32];
  undefined4 uStack_248;
  ulonglong uStack_238;
  undefined8 auStack_230 [65];
  ulonglong uStack_28;
  
                    /* 0x20ed70  778  get_segment_translations */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_268;
  if ((param_1 != (longlong *)0x0) &&
     (cVar1 = FUN_10020d560(*(undefined8 *)(lRam0000000101fddb40 + 0x668)), cVar1 != '\0')) {
    uVar2 = ea2node(param_2);
    uStack_248 = 0x53;
    lVar3 = netnode_supval(uVar2,0x11,&uStack_238,0x208);
    if ((0 < lVar3) && (uStack_238 < 0x40)) {
      uVar4 = 0;
      param_1[1] = 0;
      if (uStack_238 != 0) {
        lVar3 = 0;
        do {
          uVar2 = auStack_230[uVar4];
          if ((ulonglong)param_1[2] < lVar3 + 1U) {
            lVar3 = qvector_reserve(param_1,*param_1,lVar3 + 1U,8);
            *param_1 = lVar3;
          }
          uVar4 = uVar4 + 1;
          *(undefined8 *)(*param_1 + param_1[1] * 8) = uVar2;
          lVar3 = param_1[1] + 1;
          param_1[1] = lVar3;
        } while (uVar4 < uStack_238);
      }
    }
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_268);
  return;
}

