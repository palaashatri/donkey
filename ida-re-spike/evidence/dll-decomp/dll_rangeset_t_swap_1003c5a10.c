// requested: rangeset_t_swap
// resolved: rangeset_t_swap @ 1003c5a10


void rangeset_t_swap(ulonglong *param_1,ulonglong *param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined8 uVar6;
  undefined8 uVar7;
  bool bVar8;
  char cVar9;
  undefined4 *puVar10;
  longlong lVar11;
  undefined4 *puVar12;
  undefined4 *puVar13;
  undefined8 *puVar14;
  ulonglong uVar15;
  undefined8 *puVar16;
  undefined4 auStack_78 [4];
  undefined1 uStack_68;
  undefined7 uStack_67;
  undefined4 *puStack_60;
  longlong lStack_58;
  ulonglong uStack_50;
  int iStack_48;
  char cStack_44;
  
                    /* 0x3c5a10  1489  rangeset_t_swap */
  iStack_48 = (int)param_1[4];
  puStack_60 = (undefined4 *)0x0;
  lStack_58 = 0;
  uStack_50 = 0;
  if (iStack_48 != -1) {
    cVar9 = must_journal();
    cStack_44 = '\x01';
    if (cVar9 != '\0') goto code_r0x0001003c5a66;
  }
  cStack_44 = '\0';
code_r0x0001003c5a66:
  FUN_1003c3f40(&puStack_60,*param_1,param_1[1] * 0x10 + *param_1);
  puVar14 = (undefined8 *)*param_2;
  puVar16 = puVar14 + param_2[1] * 2;
  if ((cStack_44 != '\0') && (puVar14 < puVar16)) {
    do {
      uVar1 = uStack_50;
      uVar6 = *puVar14;
      uVar7 = puVar14[1];
      uStack_68 = 0;
      if ((auStack_78 < puStack_60) || (puStack_60 + uStack_50 * 6 <= auStack_78)) {
        bVar8 = false;
      }
      else {
        bVar8 = true;
      }
      uVar15 = lStack_58 + 1;
      if (bVar8) {
        if (uStack_50 < uVar15) {
          puVar10 = (undefined4 *)qvector_reserve(&puStack_60,0,uVar15,0x18);
          puVar13 = puVar10;
          puVar12 = puStack_60;
          lVar11 = lStack_58;
          while (lVar11 = lVar11 + -1, -1 < lVar11) {
            uVar3 = puVar12[1];
            uVar4 = puVar12[2];
            uVar5 = puVar12[3];
            *puVar13 = *puVar12;
            puVar13[1] = uVar3;
            puVar13[2] = uVar4;
            puVar13[3] = uVar5;
            *(undefined8 *)(puVar13 + 4) = *(undefined8 *)(puVar12 + 4);
            puVar12 = puVar12 + 6;
            puVar13 = puVar13 + 6;
          }
          uVar15 = uStack_50;
          goto code_r0x0001003c5ba2;
        }
      }
      else if (uStack_50 < uVar15) {
        puVar10 = (undefined4 *)qvector_reserve(&puStack_60,0,uVar15,0x18);
        lVar11 = lStack_58 + -1;
        puVar12 = puStack_60;
        puVar13 = puVar10;
        uVar15 = uStack_50;
        if (-1 < lVar11) {
          do {
            uVar3 = puVar12[1];
            uVar4 = puVar12[2];
            uVar5 = puVar12[3];
            *puVar13 = *puVar12;
            puVar13[1] = uVar3;
            puVar13[2] = uVar4;
            puVar13[3] = uVar5;
            *(undefined8 *)(puVar13 + 4) = *(undefined8 *)(puVar12 + 4);
            lVar11 = lVar11 + -1;
            puVar12 = puVar12 + 6;
            puVar13 = puVar13 + 6;
          } while (-1 < lVar11);
        }
code_r0x0001003c5ba2:
        uStack_50 = uVar1;
        qfree(puStack_60);
        puStack_60 = puVar10;
        uStack_50 = uVar15;
      }
      *(undefined8 *)(puStack_60 + lStack_58 * 6) = uVar6;
      *(undefined8 *)((longlong)(puStack_60 + lStack_58 * 6) + 8) = uVar7;
      *(ulonglong *)(puStack_60 + lStack_58 * 6 + 4) = CONCAT71(uStack_67,uStack_68);
      lStack_58 = lStack_58 + 1;
      puVar14 = puVar14 + 2;
    } while (puVar14 < puVar16);
  }
  uVar1 = *param_1;
  uVar15 = param_1[1];
  uVar2 = param_1[2];
  *param_1 = *param_2;
  param_1[1] = param_2[1];
  param_1[2] = param_2[2];
  *param_2 = uVar1;
  param_2[1] = uVar15;
  param_2[2] = uVar2;
  uVar1 = param_1[3];
  param_1[3] = param_2[3];
  param_2[3] = uVar1;
  if (puStack_60 != (undefined4 *)0x0) {
    lStack_58 = 0;
    qfree();
  }
  return;
}

