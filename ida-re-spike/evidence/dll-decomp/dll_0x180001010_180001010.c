// requested: 0x180001010
// resolved: FUN_180001010 @ 180001010


longlong * FUN_180001010(void)

{
  longlong *plVar1;
  longlong *plVar2;
  longlong lStackX_8;
  longlong *plStackX_10;
  
  lStackX_8 = func_0x00018004e89e(0x200);
  if (lStackX_8 == 0) {
    plVar1 = (longlong *)0x0;
  }
  else {
    plVar1 = (longlong *)FUN_1800035c0(lStackX_8);
  }
  plStackX_10 = plVar1;
  FUN_1800146d0(plVar1,&lStackX_8);
  if ((char)lStackX_8 == '\0') {
    (**(code **)callui_exref)(0x449,plVar1[0x3d]);
    plStackX_10 = (longlong *)0x0;
    func_0x00018004e9be(0x18006d280,plVar1);
    plVar2 = (longlong *)0x0;
  }
  else {
    plVar2 = plVar1;
    plVar1 = (longlong *)0x0;
  }
  if (plVar2 != (longlong *)0x0) {
    (**(code **)(*plVar2 + 8))(plVar2,1);
  }
  return plVar1;
}

