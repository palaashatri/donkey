// requested: delete_imports
// resolved: delete_imports @ 1003029d0


longlong * delete_imports(void)

{
  undefined8 *puVar1;
  undefined8 *puVar2;
  longlong *plVar3;
  longlong lVar4;
  longlong lVar5;
  longlong *plVar6;
  undefined8 *puVar7;
  longlong lVar8;
  longlong *plVar9;
  longlong *plVar10;
  longlong *plVar11;
  longlong *plVar12;
  longlong *plVar13;
  undefined1 auStackX_1a [14];
  undefined1 auStack_18 [2];
  undefined1 auStack_16 [14];
  
                    /* 0x3029d0  317  delete_imports */
  lVar5 = lRam0000000101fddb40;
  lVar4 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  for (lVar8 = func_0x000100364660(*(undefined8 *)(lVar4 + 0x738),0x41); lVar8 != -1;
      lVar8 = func_0x0001003646e0(*(undefined8 *)(lVar4 + 0x738),lVar8,0x41)) {
    FUN_1002fe8c0(lVar4 + 0x738,lVar5,lVar8);
  }
  func_0x000100111ea0(3,0);
  FUN_1003aea00(auStack_18,auStackX_1a + -0x42,1);
  plVar9 = (longlong *)func_0x000100285900(auStackX_1a + -0x42,1);
  lVar4 = *(longlong *)(lVar5 + 0x668);
  if (*(ulonglong *)(lVar4 + 0x750) != 0) {
    plVar9 = *(longlong **)(lVar4 + 0x748);
    if (*(ulonglong *)(lVar4 + 0x750) < *(ulonglong *)(lVar4 + 0x778) >> 3) {
      plVar3 = (longlong *)*plVar9;
      if (plVar3 == plVar9) {
        return plVar9;
      }
      puVar1 = *(undefined8 **)(lVar4 + 0x748);
      lVar8 = *(longlong *)(lVar4 + 0x758);
      puVar2 = (undefined8 *)plVar3[1];
      plVar6 = (longlong *)
               ((((ulonglong)*(byte *)((longlong)plVar3 + 0x17) ^
                 ((((((((ulonglong)*(byte *)(plVar3 + 2) ^ 0xcbf29ce484222325) * 0x100000001b3 ^
                      (ulonglong)*(byte *)((longlong)plVar3 + 0x11)) * 0x100000001b3 ^
                     (ulonglong)*(byte *)((longlong)plVar3 + 0x12)) * 0x100000001b3 ^
                    (ulonglong)*(byte *)((longlong)plVar3 + 0x13)) * 0x100000001b3 ^
                   (ulonglong)*(byte *)((longlong)plVar3 + 0x14)) * 0x100000001b3 ^
                  (ulonglong)*(byte *)((longlong)plVar3 + 0x15)) * 0x100000001b3 ^
                 (ulonglong)*(byte *)((longlong)plVar3 + 0x16)) * 0x100000001b3) * 0x100000001b3 &
                *(ulonglong *)(lVar4 + 0x770)) * 0x10 + lVar8);
      plVar11 = (longlong *)*plVar6;
      plVar13 = (longlong *)plVar6[1];
      plVar10 = plVar3;
      while( true ) {
        plVar12 = (longlong *)*plVar10;
        if (plVar10[6] != 0) {
          plVar10[7] = 0;
          func_0x0001003afc60();
          plVar10[6] = 0;
          plVar10[8] = 0;
        }
        if (plVar10[3] != 0) {
          plVar10[4] = 0;
          func_0x0001003afc60();
          plVar10[3] = 0;
          plVar10[5] = 0;
        }
        func_0x0001015ef9d4(plVar10,0x50);
        *(longlong *)(lVar4 + 0x750) = *(longlong *)(lVar4 + 0x750) + -1;
        if (plVar10 == plVar13) break;
        plVar10 = plVar12;
        if (plVar12 == plVar9) {
          if (plVar11 == plVar3) {
            *plVar6 = (longlong)plVar12;
          }
code_r0x0001002fe08c:
          *puVar2 = plVar12;
          plVar12[1] = (longlong)puVar2;
          return plVar9;
        }
      }
      if (plVar11 == plVar3) {
        *plVar6 = (longlong)puVar1;
        puVar7 = puVar1;
      }
      else {
        puVar7 = puVar2;
      }
      plVar6[1] = (longlong)puVar7;
      while (plVar12 != plVar9) {
        plVar13 = (longlong *)
                  (((((((((((ulonglong)*(byte *)(plVar12 + 2) ^ 0xcbf29ce484222325) * 0x100000001b3
                          ^ (ulonglong)*(byte *)((longlong)plVar12 + 0x11)) * 0x100000001b3 ^
                         (ulonglong)*(byte *)((longlong)plVar12 + 0x12)) * 0x100000001b3 ^
                        (ulonglong)*(byte *)((longlong)plVar12 + 0x13)) * 0x100000001b3 ^
                       (ulonglong)*(byte *)((longlong)plVar12 + 0x14)) * 0x100000001b3 ^
                      (ulonglong)*(byte *)((longlong)plVar12 + 0x15)) * 0x100000001b3 ^
                     (ulonglong)*(byte *)((longlong)plVar12 + 0x16)) * 0x100000001b3 ^
                    (ulonglong)*(byte *)((longlong)plVar12 + 0x17)) * 0x100000001b3 &
                   *(ulonglong *)(lVar4 + 0x770)) * 0x10 + lVar8);
        plVar3 = (longlong *)plVar13[1];
        plVar11 = plVar12;
        while( true ) {
          plVar12 = (longlong *)*plVar11;
          if (plVar11[6] != 0) {
            plVar11[7] = 0;
            func_0x0001003afc60();
            plVar11[6] = 0;
            plVar11[8] = 0;
          }
          if (plVar11[3] != 0) {
            plVar11[4] = 0;
            func_0x0001003afc60();
            plVar11[3] = 0;
            plVar11[5] = 0;
          }
          func_0x0001015ef9d4(plVar11,0x50);
          *(longlong *)(lVar4 + 0x750) = *(longlong *)(lVar4 + 0x750) + -1;
          if (plVar11 == plVar3) break;
          plVar11 = plVar12;
          if (plVar12 == plVar9) {
            *plVar13 = (longlong)plVar12;
            goto code_r0x0001002fe08c;
          }
        }
        *plVar13 = (longlong)puVar1;
        plVar13[1] = (longlong)puVar1;
      }
      goto code_r0x0001002fe08c;
    }
    FUN_100061470(lVar4 + 0x748);
    *(undefined8 *)*(undefined8 *)(lVar4 + 0x748) = *(undefined8 *)(lVar4 + 0x748);
    *(longlong *)(*(longlong *)(lVar4 + 0x748) + 8) = *(longlong *)(lVar4 + 0x748);
    *(undefined8 *)(lVar4 + 0x750) = 0;
    plVar9 = (longlong *)
             FUN_100061710(*(undefined8 *)(lVar4 + 0x758),*(undefined8 *)(lVar4 + 0x760),
                           auStackX_1a + -0x12);
  }
  return plVar9;
}

