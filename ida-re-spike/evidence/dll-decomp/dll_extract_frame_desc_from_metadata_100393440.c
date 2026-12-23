// requested: extract_frame_desc_from_metadata
// resolved: extract_frame_desc_from_metadata @ 100393440


void extract_frame_desc_from_metadata(longlong *param_1,ulonglong param_2,ulonglong param_3)

{
  char cVar1;
  undefined2 uVar2;
  uint uVar3;
  longlong lVar4;
  uint uVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  ulonglong uStackX_10;
  
                    /* 0x393440  422  extract_frame_desc_from_metadata */
  if (param_2 <= param_3) {
    uStackX_10 = param_2;
    lVar4 = unpack_dq(&uStackX_10,param_3);
    uVar6 = uStackX_10;
    if (param_2 < uStackX_10) {
      *param_1 = lVar4 + -1;
      lVar4 = unpack_dq(&uStackX_10,param_3);
      uVar7 = uStackX_10;
      if (uVar6 < uStackX_10) {
        param_1[1] = lVar4 + -1;
        uVar2 = unpack_dw(&uStackX_10,param_3);
        uVar6 = uStackX_10;
        *(undefined2 *)(param_1 + 2) = uVar2;
        if ((uVar7 < uStackX_10) &&
           (uVar3 = unpack_dd(&uStackX_10,param_3), uVar7 = uStackX_10, uVar6 < uStackX_10)) {
          FUN_10038cb80(param_1 + 3,uVar3);
          uVar6 = 0;
          if (uVar3 != 0) {
            while( true ) {
              cVar1 = FUN_100388aa0(uVar6 * 0x1a0 + param_1[3],&uStackX_10,param_3 - uVar7,6);
              if ((cVar1 == '\0') ||
                 (uVar5 = (int)uVar6 + 1, uVar6 = (ulonglong)uVar5, uVar3 <= uVar5)) break;
              uVar7 = uStackX_10;
            }
          }
        }
      }
    }
  }
  return;
}

