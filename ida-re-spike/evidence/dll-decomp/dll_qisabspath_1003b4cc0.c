// requested: qisabspath
// resolved: qisabspath @ 1003b4cc0


bool qisabspath(char *param_1)

{
  int iVar1;
  
                    /* 0x3b4cc0  1382  qisabspath */
  if (param_1[1] == ':') {
    iVar1 = tolower(*param_1);
    if (iVar1 - 0x61U < 0x1a) {
      param_1 = param_1 + 2;
    }
  }
  if (*param_1 == '/') {
    return true;
  }
  return *param_1 == '\\';
}

