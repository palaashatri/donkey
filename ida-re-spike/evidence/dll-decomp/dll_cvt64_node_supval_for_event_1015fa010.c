// requested: cvt64_node_supval_for_event
// resolved: cvt64_node_supval_for_event @ 1015fa010


undefined8 cvt64_node_supval_for_event(ulonglong *param_1,ulonglong *param_2,ulonglong param_3)

{
  uint uVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  ulonglong *puVar5;
  ulonglong *puVar6;
  ulonglong uVar7;
  longlong lVar8;
  ulonglong auStackX_10 [2];
  ulonglong uStackX_20;
  
                    /* 0x15fa010  252  cvt64_node_supval_for_event */
  if (param_2 == (ulonglong *)0x0) {
    return 0;
  }
  uVar2 = *param_1;
  puVar6 = (ulonglong *)param_1[3];
  lVar8 = (longlong)(int)param_1[4];
  uVar4 = 0;
  if (param_3 != 0) {
    do {
      if ((*param_2 == uVar2) && ((char)param_2[1] == (char)param_1[1])) {
        uVar3 = param_2[2];
        if ((uVar3 == 0) && (uVar7 = param_1[2], (param_2[1] & 0x800000) == 0)) {
code_r0x0001015fa08f:
          uVar1 = (uint)param_2[1];
          if ((uVar1 >> 9 & 1) == 0) {
            if ((uVar1 >> 0xc & 1) == 0) {
              puVar5 = auStackX_10;
              auStackX_10[0] = uVar2;
            }
            else {
              uVar4 = *puVar6;
              puVar5 = &uStackX_20;
              puVar6 = auStackX_10;
              auStackX_10[0] = CONCAT71(auStackX_10[0]._1_7_,(char)uVar4);
              lVar8 = 1;
              uStackX_20 = uVar2;
            }
          }
          else {
            auStackX_10[0] = (ulonglong)(uint)*puVar6;
            if (((uVar1 >> 0xd & 1) != 0) && (auStackX_10[0] == 0xffffffff)) {
              auStackX_10[0] = 0xffffffffffffffff;
            }
            puVar5 = &uStackX_20;
            puVar6 = auStackX_10;
            lVar8 = 8;
            uStackX_20 = uVar2;
          }
          func_0x0001003639d0(puVar5,uRam0000000101fddb40,uVar7,puVar6,lVar8,(char)param_1[1]);
          return 1;
        }
        if ((uVar3 & 0xffffffff) == param_1[2]) {
          uVar7 = uVar3;
          goto code_r0x0001015fa08f;
        }
      }
      uVar4 = uVar4 + 1;
      param_2 = param_2 + 3;
    } while (uVar4 < param_3);
  }
  return 0;
}

