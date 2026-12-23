// requested: rotate_left
// resolved: rotate_left @ 1003b7a90


ulonglong rotate_left(ulonglong param_1,uint param_2,ulonglong param_3,ulonglong param_4)

{
  undefined1 auVar1 [16];
  byte bVar2;
  longlong lVar3;
  byte bVar4;
  byte bVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  
                    /* 0x3b7a90  1578  rotate_left */
  uVar6 = 0x40;
  if (param_4 < 0x41) {
    uVar6 = param_4;
  }
  if (0x40 < uVar6 + param_3) {
    param_3 = 0x40 - uVar6;
  }
  if (param_3 < 2) {
    return param_1;
  }
  if ((int)param_2 < 0) {
    param_2 = param_2 + (int)param_3;
  }
  auVar1._8_8_ = 0;
  auVar1._0_8_ = param_3;
  if (SUB164(ZEXT416(param_2) % auVar1,0) == 0) {
    return param_1;
  }
  lVar3 = 0;
  if (param_3 != 0x40) {
    lVar3 = 1L << ((byte)param_3 & 0x3f);
  }
  bVar2 = SUB161(ZEXT416(param_2) % auVar1,0);
  bVar4 = (byte)param_3 - bVar2;
  bVar5 = (byte)uVar6;
  uVar8 = lVar3 - 1U << (bVar5 & 0x3f);
  uVar7 = (uVar8 & param_1) >> (bVar5 & 0x3f);
  uVar6 = (1L << (bVar4 & 0x3f)) - 1;
  return (((lVar3 - 1U ^ uVar6) & uVar7) >> (bVar4 & 0x3f) | (uVar6 & uVar7) << (bVar2 & 0x3f)) <<
         (bVar5 & 0x3f) | ~uVar8 & param_1;
}

