// requested: set_op_tinfo
// resolved: set_op_tinfo @ 1002047b0


ulonglong set_op_tinfo(ulonglong param_1,uint param_2,char *param_3)

{
  longlong lVar1;
  longlong *plVar2;
  longlong *plVar3;
  ulonglong *puVar4;
  bool bVar5;
  char cVar6;
  longlong *plVar7;
  ulonglong uVar8;
  longlong *plVar9;
  undefined1 auStackX_8 [8];
  ulonglong uStack_68;
  uint uStack_60;
  longlong alStack_58 [6];
  
                    /* 0x2047b0  1662  set_op_tinfo */
  puVar4 = *(ulonglong **)(lRam0000000101fddb40 + 0x668);
  uVar8 = *puVar4;
  lVar1 = *(longlong *)(uVar8 + 0x6f8);
  if (0xff < param_2) {
    return uVar8 & 0xffffffffffffff00;
  }
  alStack_58[3] = 0;
  alStack_58[4] = 0;
  alStack_58[5] = 0;
  alStack_58[0] = 0;
  alStack_58[1] = 0;
  alStack_58[2] = 0;
  if (((param_3 == (char *)0x0) || (*param_3 == '\0')) ||
     (cVar6 = serialize_tinfo(alStack_58 + 3,alStack_58,0,param_3,0x110), cVar6 != '\0')) {
    FUN_10006c370(0xe,param_1,param_2,alStack_58[3],alStack_58[0]);
    cVar6 = FUN_100204120(puVar4,param_1,(param_2 + 9) * 0x1000,alStack_58[3],alStack_58[0]);
    if (cVar6 != '\0') {
      if ((ulonglong)alStack_58[4] < 2) {
        if (param_2 == 0) {
          clr_abits(param_1);
        }
        else if (param_2 == 1) {
          clr_abits(param_1);
        }
      }
      else if ((param_2 == 0) || (param_2 == 1)) {
        set_abits(param_1);
      }
      uStack_68 = param_1;
      uStack_60 = param_2;
      if ((ulonglong)alStack_58[4] < 2) {
        plVar2 = *(longlong **)(lVar1 + 0x18);
        plVar3 = (longlong *)plVar2[1];
        cVar6 = *(char *)((longlong)plVar3 + 0x19);
        plVar9 = plVar2;
        while (cVar6 == '\0') {
          if (((ulonglong)plVar3[4] < param_1) ||
             ((plVar3[4] == param_1 && ((int)plVar3[5] < (int)param_2)))) {
            bVar5 = true;
          }
          else {
            bVar5 = false;
            plVar9 = plVar3;
          }
          plVar7 = plVar3 + 2;
          if (!bVar5) {
            plVar7 = plVar3;
          }
          plVar3 = (longlong *)*plVar7;
          cVar6 = *(char *)((longlong)plVar3 + 0x19);
        }
        if ((((*(char *)((longlong)plVar9 + 0x19) == '\0') && ((ulonglong)plVar9[4] <= param_1)) &&
            ((param_1 != plVar9[4] || ((int)plVar9[5] <= (int)param_2)))) && (plVar9 != plVar2)) {
          FUN_1002014a0(auStackX_8,lVar1 + 0x18,plVar9,0x9d);
        }
      }
      else {
        FUN_1002016d0(lVar1 + 0x18,&uStack_68,param_3,0x9c);
      }
      FUN_10006c370(0xf,param_1,param_2,alStack_58[3],alStack_58[0]);
      uVar8 = 1;
      goto code_r0x00010020442d;
    }
  }
  uVar8 = 0;
code_r0x00010020442d:
  if (alStack_58[0] != 0) {
    alStack_58[1] = 0;
    qfree();
    alStack_58[0] = 0;
    alStack_58[2] = 0;
  }
  if (alStack_58[3] != 0) {
    alStack_58[4] = 0;
    qfree();
  }
  return uVar8;
}

