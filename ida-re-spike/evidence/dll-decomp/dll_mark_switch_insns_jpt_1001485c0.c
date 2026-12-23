// requested: mark_switch_insns_jpt
// resolved: mark_switch_insns_jpt @ 1001485c0


void mark_switch_insns_jpt(longlong param_1,uint param_2,int param_3)

{
  uint uVar1;
  longlong lVar2;
  longlong lVar3;
  uint *puVar4;
  longlong *plVar5;
  bool bVar6;
  char cVar7;
  longlong *plVar8;
  longlong *plVar9;
  longlong *plVar10;
  uint uVar11;
  ulonglong uVar12;
  longlong *plVar13;
  undefined1 auStackX_18 [8];
  uint uStackX_20;
  
                    /* 0x1485c0  1119  mark_switch_insns_jpt */
  plVar5 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  plVar13 = (longlong *)(param_1 + 0x180);
  uVar1 = **(uint **)(param_1 + 0x178);
  uStackX_20 = param_3 + param_2;
  uVar11 = 0;
  do {
    if (((uVar1 & 0x40000) == 0) || (uVar11 <= param_2)) {
      bVar6 = false;
    }
    else {
      bVar6 = true;
    }
    lVar2 = *plVar13;
    lVar3 = *plVar5;
    if (lVar2 != -1) {
      if (lVar2 != *(longlong *)(param_1 + 0x180)) {
        plVar10 = *(longlong **)(param_1 + 0x2b0);
        plVar8 = plVar10 + *(longlong *)(param_1 + 0x2b8);
        for (; plVar10 != plVar8; plVar10 = plVar10 + 1) {
          if (lVar2 == *plVar10) goto code_r0x000100145d38;
        }
        if (!bVar6) {
          puVar4 = *(uint **)(param_1 + 0x178);
          if (((*puVar4 & 0x800000) == 0) || (puVar4[0x14] == 1)) {
            auStackX_18[0] = 3;
            netnode_supset(*(undefined8 *)(*(longlong *)(lVar3 + 600) + 0x68),lVar2,auStackX_18,1,
                           0x100);
          }
          else {
            plVar8 = *(longlong **)(puVar4 + 0x18);
            for (plVar10 = plVar8; plVar10 != plVar8 + *(longlong *)(puVar4 + 0x1a);
                plVar10 = plVar10 + 1) {
              if (lVar2 == *plVar10) goto code_r0x000100145d7a;
            }
            uVar12 = *(longlong *)(puVar4 + 0x1a) + 1;
            if (*(ulonglong *)(puVar4 + 0x1c) < uVar12) {
              plVar8 = (longlong *)qvector_reserve(puVar4 + 0x18,plVar8,uVar12,8);
              *(longlong **)(puVar4 + 0x18) = plVar8;
            }
            plVar8[*(longlong *)(puVar4 + 0x1a)] = lVar2;
            *(longlong *)(puVar4 + 0x1a) = *(longlong *)(puVar4 + 0x1a) + 1;
          }
          goto code_r0x000100145d7a;
        }
      }
code_r0x000100145d38:
      cVar7 = netnode_charval(*(undefined8 *)(*(longlong *)(lVar3 + 600) + 0x68),lVar2);
      if (cVar7 == '\x03') {
        func_0x000100364590(*(undefined8 *)(*(longlong *)(lVar3 + 600) + 0x68),lVar2);
      }
    }
code_r0x000100145d7a:
    uVar11 = uVar11 + 1;
    plVar13 = plVar13 + 1;
    if (uStackX_20 < uVar11) {
      plVar8 = *(longlong **)(param_1 + 0x2c8);
      plVar13 = plVar8 + *(longlong *)(param_1 + 0x2d0);
      do {
        if (plVar8 == plVar13) {
          return;
        }
        lVar2 = *plVar8;
        lVar3 = *plVar5;
        if (lVar2 != -1) {
          if (lVar2 == *(longlong *)(param_1 + 0x180)) {
code_r0x000100145ea2:
            cVar7 = netnode_charval(*(undefined8 *)(*(longlong *)(lVar3 + 600) + 0x68),lVar2,0x100);
            if (cVar7 == '\x03') {
              func_0x000100364590(*(undefined8 *)(*(longlong *)(lVar3 + 600) + 0x68),lVar2,0x100);
            }
          }
          else {
            plVar9 = *(longlong **)(param_1 + 0x2b0);
            plVar10 = plVar9 + *(longlong *)(param_1 + 0x2b8);
            for (; plVar9 != plVar10; plVar9 = plVar9 + 1) {
              if (lVar2 == *plVar9) goto code_r0x000100145ea2;
            }
            puVar4 = *(uint **)(param_1 + 0x178);
            if (((*puVar4 & 0x800000) == 0) || (puVar4[0x14] == 1)) {
              auStackX_18[0] = 3;
              netnode_supset(*(undefined8 *)(*(longlong *)(lVar3 + 600) + 0x68),lVar2,auStackX_18,1,
                             0x100);
            }
            else {
              plVar10 = *(longlong **)(puVar4 + 0x18);
              for (plVar9 = plVar10; plVar9 != plVar10 + *(longlong *)(puVar4 + 0x1a);
                  plVar9 = plVar9 + 1) {
                if (lVar2 == *plVar9) goto code_r0x000100145edd;
              }
              uVar12 = *(longlong *)(puVar4 + 0x1a) + 1;
              if (*(ulonglong *)(puVar4 + 0x1c) < uVar12) {
                plVar10 = (longlong *)qvector_reserve(puVar4 + 0x18,plVar10,uVar12,8);
                *(longlong **)(puVar4 + 0x18) = plVar10;
              }
              plVar10[*(longlong *)(puVar4 + 0x1a)] = lVar2;
              *(longlong *)(puVar4 + 0x1a) = *(longlong *)(puVar4 + 0x1a) + 1;
            }
          }
        }
code_r0x000100145edd:
        plVar8 = plVar8 + 1;
      } while( true );
    }
  } while( true );
}

