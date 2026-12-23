// requested: qtell
// resolved: qtell @ 1003b77b0


longlong qtell(undefined8 param_1)

{
  longlong lVar1;
  
                    /* 0x3b77b0  1444  qtell */
  lVar1 = _lseeki64(param_1,0,1);
  if (lVar1 == -1) {
    func_0x0001003b4090(1);
  }
  return lVar1;
}

