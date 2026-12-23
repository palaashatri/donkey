// requested: qlocaltime
// resolved: qlocaltime @ 1003af780


uint qlocaltime(undefined8 param_1,longlong param_2)

{
  uint in_EAX;
  longlong alStackX_10 [3];
  
                    /* 0x3af780  1388  qlocaltime */
  if (-1 < param_2) {
    alStackX_10[0] = param_2;
    in_EAX = _localtime64_s(param_1,alStackX_10);
    if (in_EAX == 0) {
      return 1;
    }
  }
  return in_EAX & 0xffffff00;
}

