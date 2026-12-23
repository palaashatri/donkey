// requested: netnode_inited
// resolved: netnode_inited @ 100367740


undefined8 netnode_inited(void)

{
  char cVar1;
  
                    /* 0x367740  1183  netnode_inited */
  cVar1 = func_0x00010009ef90();
  if ((cVar1 == '\0') || (**(longlong **)(lRam0000000101fddb40 + 0x6a8) == 0)) {
    return 0;
  }
  return 1;
}

