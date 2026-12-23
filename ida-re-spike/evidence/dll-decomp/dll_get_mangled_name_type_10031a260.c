// requested: get_mangled_name_type
// resolved: get_mangled_name_type @ 10031a260


undefined8 get_mangled_name_type(longlong param_1)

{
  uint uVar1;
  undefined8 uVar2;
  longlong alStack_28 [4];
  
                    /* 0x31a260  685  get_mangled_name_type */
  if (param_1 == 0) {
    return 2;
  }
  alStack_28[0] = 0;
  alStack_28[1] = 0;
  uVar2 = 0;
  alStack_28[2] = 0;
  uVar1 = demangle_name(alStack_28,param_1,0xea3be67,1);
  if ((int)uVar1 < 1) {
    uVar2 = 2;
  }
  else if ((uVar1 & 0xf) == 0) {
    if ((uVar1 & 0x1040000) == 0) {
      uVar2 = 1;
    }
  }
  else if ((uVar1 & 0xf) == 0xf) {
    uVar2 = 2;
  }
  if (alStack_28[0] != 0) {
    func_0x0001003afc60();
  }
  return uVar2;
}

