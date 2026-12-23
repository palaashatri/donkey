// requested: get_segment_cmt
// resolved: get_segment_cmt @ 100084550


ulonglong get_segment_cmt(longlong *param_1,undefined8 *param_2,char param_3)

{
  uint uVar1;
  ulonglong uVar2;
  undefined8 uVar3;
  longlong lVar4;
  longlong lVar5;
  undefined8 *puVar6;
  longlong lVar7;
  longlong lVar8;
  int iVar9;
  longlong lStack_48;
  ulonglong uStack_40;
  ulonglong uStack_38;
  
                    /* 0x84550  776  get_segment_cmt */
  puVar6 = (undefined8 *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x538);
  if ((param_2 != (undefined8 *)0x0) &&
     (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x558) != 0)) {
    uVar1 = 0x43;
    if (param_3 != '\0') {
      uVar1 = 0x52;
    }
    uVar2 = netnode_qsupstr(*puVar6,param_1,*param_2,uVar1 | 0x100);
    if (0 < (longlong)uVar2) {
      if ((3 < uVar2) && (*(int *)*param_1 == 0x1020304)) {
        uVar3 = ea2node(*param_2);
        lVar4 = FUN_10013d000(*puVar6,uVar3,uVar1);
        if (lVar4 != -1) {
          lStack_48 = 0;
          uStack_40 = 0;
          iVar9 = 0;
          uStack_38 = 0;
          lVar5 = netnode_qsupstr(lVar4,param_1,0,0x53);
          while (-1 < lVar5) {
            lVar5 = 0;
            if (iVar9 != 0) {
              lVar8 = uStack_40 - 1;
              if (uStack_40 == 0) {
                lVar8 = lVar5;
              }
              uVar2 = lVar8 + 2;
              if (uStack_38 < uVar2) {
                lStack_48 = qvector_reserve(&lStack_48,lStack_48,uVar2,1);
              }
              *(undefined1 *)(lStack_48 + lVar8) = 10;
              *(undefined1 *)(lStack_48 + 1 + lVar8) = 0;
              uStack_40 = uVar2;
            }
            lVar8 = param_1[1] + -1;
            if (param_1[1] == 0) {
              lVar8 = lVar5;
            }
            if (lVar8 != 0) {
              lVar7 = uStack_40 - 1;
              if (uStack_40 == 0) {
                lVar7 = lVar5;
              }
              uVar2 = lVar8 + lVar7 + 1;
              if (uStack_38 < uVar2) {
                lStack_48 = qvector_reserve(&lStack_48,lStack_48,uVar2,1);
              }
              *(undefined1 *)(lStack_48 + lVar8 + lVar7) = 0;
              uStack_40 = uVar2;
              func_0x0001015f0de4(lStack_48 + lVar7,*param_1,lVar8);
            }
            iVar9 = iVar9 + 1;
            lVar5 = netnode_qsupstr(lVar4,param_1,(longlong)iVar9,0x53);
          }
          lVar4 = *param_1;
          lVar5 = param_1[1];
          lVar8 = param_1[2];
          *param_1 = lStack_48;
          param_1[1] = uStack_40;
          param_1[2] = uStack_38;
          lStack_48 = lVar4;
          uStack_40 = lVar5;
          uStack_38 = lVar8;
          uVar2 = FUN_10009f820(param_1);
          if (lStack_48 != 0) {
            uStack_40 = 0;
            func_0x0001003afc60();
          }
          return uVar2;
        }
      }
      return uVar2;
    }
  }
  return 0xffffffffffffffff;
}

