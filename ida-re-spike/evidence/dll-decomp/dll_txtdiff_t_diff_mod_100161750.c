// requested: txtdiff_t_diff_mod
// resolved: txtdiff_t_diff_mod @ 100161750


void txtdiff_t_diff_mod(longlong param_1)

{
  ulonglong uVar1;
  longlong lVar2;
  ulonglong uVar3;
  longlong *plVar4;
  longlong lVar5;
  longlong *plVar6;
  longlong lVar7;
  ulonglong uVar8;
  longlong lVar9;
  longlong lVar10;
  
  FUN_10015fd60();
  uVar8 = 0;
  uVar3 = *(ulonglong *)(param_1 + 0x40);
  if (uVar3 != 0) {
    lVar10 = 0;
    do {
      plVar6 = (longlong *)(*(longlong *)(param_1 + 0x38) + lVar10);
      if ((((int)plVar6[6] == 2) && (uVar8 + 1 < uVar3)) && ((int)plVar6[0xd] == 1)) {
        uVar3 = plVar6[1];
        uVar1 = plVar6[8];
        if (uVar3 == uVar1) {
          *(undefined4 *)(plVar6 + 0xd) = 3;
          lVar9 = *(longlong *)(param_1 + 0x38) + lVar10;
          lVar7 = *(longlong *)(lVar9 + 0x50);
          lVar5 = *(longlong *)(lVar9 + 0x58);
          lVar2 = *(longlong *)(lVar9 + 0x60);
          *(longlong *)(lVar9 + 0x50) = *plVar6;
          *(longlong *)(lVar9 + 0x58) = plVar6[1];
          *(longlong *)(lVar9 + 0x60) = plVar6[2];
          *plVar6 = lVar7;
          plVar6[1] = lVar5;
          plVar6[2] = lVar2;
          lVar7 = *(longlong *)(param_1 + 0x38) + lVar10;
          FUN_10015f6a0(lVar7);
          func_0x0001015f0dc6(lVar7,lVar7 + 0x38,
                              (((*(longlong *)(param_1 + 0x40) * 0x38 - lVar7) +
                               *(longlong *)(param_1 + 0x38)) / 0x38 + -1) * 0x38);
          *(longlong *)(param_1 + 0x40) = *(longlong *)(param_1 + 0x40) + -1;
        }
        else {
          *(undefined4 *)(plVar6 + 6) = 3;
          lVar7 = *(longlong *)(param_1 + 0x38);
          if (uVar3 < uVar1) {
            lVar5 = *(longlong *)(lVar10 + 0x18 + lVar7);
            lVar2 = *(longlong *)(lVar10 + 0x20 + lVar7);
            lVar9 = *(longlong *)(lVar10 + 0x28 + lVar7);
            *(longlong *)(lVar10 + 0x18 + lVar7) = *plVar6;
            *(longlong *)(lVar10 + 0x20 + lVar7) = plVar6[1];
            *(longlong *)(lVar10 + 0x28 + lVar7) = plVar6[2];
            *plVar6 = lVar5;
            plVar6[1] = lVar2;
            plVar6[2] = lVar9;
            FUN_100089700(plVar6,plVar6 + 7);
            FUN_10015ffd0(plVar6,*plVar6 + uVar3 * 0x18,*plVar6 + plVar6[1] * 0x18);
            lVar5 = plVar6[7];
            lVar7 = lVar5 + uVar3 * 0x18;
          }
          else {
            FUN_100089700(lVar7 + 0x18 + lVar10,plVar6);
            plVar4 = (longlong *)(*(longlong *)(param_1 + 0x38) + 0x18 + lVar10);
            FUN_10015ffd0(plVar4,*plVar4 + uVar1 * 0x18,*plVar4 + plVar4[1] * 0x18);
            lVar7 = *plVar6;
            lVar5 = plVar6[1];
            lVar2 = plVar6[2];
            *plVar6 = plVar6[7];
            plVar6[1] = plVar6[8];
            plVar6[2] = plVar6[9];
            plVar6[7] = lVar7;
            plVar6[8] = lVar5;
            plVar6[9] = lVar2;
            *(undefined4 *)(lVar10 + 0x68 + *(longlong *)(param_1 + 0x38)) = 2;
            lVar5 = plVar6[7];
            lVar7 = uVar1 * 0x18 + lVar5;
          }
          FUN_10015ffd0(plVar6 + 7,lVar5,lVar7);
        }
      }
      uVar8 = uVar8 + 1;
      lVar10 = lVar10 + 0x38;
      uVar3 = *(ulonglong *)(param_1 + 0x40);
    } while (uVar8 < uVar3);
  }
  return;
}

