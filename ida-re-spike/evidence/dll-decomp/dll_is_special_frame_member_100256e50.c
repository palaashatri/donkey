// requested: is_special_frame_member
// resolved: is_special_frame_member @ 100256e50


undefined8 is_special_frame_member(undefined8 param_1)

{
  longlong lVar1;
  undefined8 uVar2;
  undefined8 uStackX_10;
  undefined8 uStack_98;
  undefined8 uStack_90;
  longlong lStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  longlong lStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  undefined8 uStack_28;
  undefined4 uStack_20;
  undefined8 uStack_18;
  undefined1 uStack_10;
  
                    /* 0x256e50  1028  is_special_frame_member */
  uStackX_10 = 0;
  uStack_98 = 0;
  uStack_90 = 0;
  lStack_88 = 0;
  uStack_80 = 0;
  uStack_78 = 0;
  lStack_70 = 0;
  uStack_68 = 0;
  uStack_60 = 0;
  uStack_58 = 0;
  uStack_50 = 0;
  uStack_28 = 1;
  uStack_20 = 0xffffffff;
  uStack_18 = 0;
  uStack_10 = 0;
  lVar1 = get_udm_by_tid(&uStackX_10,&uStack_98,param_1);
  if ((lVar1 == -1) || (((uStack_18._4_4_ >> 0xc & 1) == 0 && ((uStack_18._4_4_ >> 0xd & 1) == 0))))
  {
    uVar2 = 0;
  }
  else {
    uVar2 = 1;
  }
  clear_tinfo_t(&uStack_58);
  if (lStack_70 != 0) {
    uStack_68 = 0;
    func_0x0001003afc60();
    lStack_70 = 0;
    uStack_60 = 0;
  }
  if (lStack_88 != 0) {
    uStack_80 = 0;
    func_0x0001003afc60();
    lStack_88 = 0;
    uStack_78 = 0;
  }
  clear_tinfo_t(&uStackX_10);
  return uVar2;
}

