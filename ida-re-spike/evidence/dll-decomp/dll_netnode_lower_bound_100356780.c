// requested: netnode_lower_bound
// resolved: netnode_lower_bound @ 100356780


uint netnode_lower_bound(uint param_1,int param_2,uint param_3)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  short *psVar3;
  short *psVar4;
  char *pcVar5;
  uint *puVar6;
  longlong lVar7;
  uint uVar8;
  
                    /* 0x356780  1185  netnode_lower_bound */
  puVar1 = *(undefined8 **)(lRam0000000101fc2c48 + 0x5e8);
  uVar8 = 0xffffffff;
  if (param_1 != 0xffffffff) {
    if ((param_3 >> 8 & 1) != 0) {
      param_3 = param_3 & 0xfffffeff;
      if (pcRam0000000101fcac38 != (code *)0x0) {
        param_2 = (*pcRam0000000101fcac38)(param_2);
      }
    }
    if (param_2 == 0) {
      *(undefined2 *)((longlong)puVar1 + 0x2d) = 6;
      *(uint *)(puVar1 + 6) =
           param_1 >> 0x18 | (param_1 & 0xff0000) >> 8 | (param_1 & 0xff00) << 8 | param_1 << 0x18;
      *(char *)((longlong)puVar1 + 0x34) = (char)param_3;
    }
    else {
      FUN_100359140(puVar1,param_1,param_3,param_2 + -1,1);
    }
    uVar2 = *puVar1;
    FUN_1015f1480(uVar2);
    psVar3 = (short *)func_0x0001015f1db0(uVar2);
    lVar7 = 0;
    if (psVar3 != (short *)0x0) {
      lVar7 = (longlong)psVar3 + -1;
    }
    if (lVar7 != 0) {
      psVar4 = (short *)0x1;
      if (psVar3 != (short *)0x0) {
        psVar4 = psVar3;
      }
      if (*psVar4 == 10) {
        pcVar5 = (char *)0x8;
        if (psVar3 != (short *)0x0) {
          pcVar5 = (char *)((longlong)psVar3 + 7);
        }
        if ((int)*pcVar5 == (param_3 & 0xff)) {
          puVar6 = (uint *)0x4;
          if (psVar3 != (short *)0x0) {
            puVar6 = (uint *)((longlong)psVar3 + 3);
          }
          if (*puVar6 ==
              (param_1 >> 0x18 | (param_1 & 0xff0000) >> 8 | (param_1 & 0xff00) << 8 |
              param_1 << 0x18)) {
            puVar6 = (uint *)0x9;
            if (psVar3 != (short *)0x0) {
              puVar6 = (uint *)(psVar3 + 4);
            }
            uVar8 = *puVar6;
            uVar8 = uVar8 >> 0x18 | (uVar8 & 0xff0000) >> 8 | (uVar8 & 0xff00) << 8 | uVar8 << 0x18;
          }
        }
      }
    }
  }
  return uVar8;
}

