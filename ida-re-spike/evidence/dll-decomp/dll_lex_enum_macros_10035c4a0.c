// requested: lex_enum_macros
// resolved: lex_enum_macros @ 10035c4a0


undefined8 lex_enum_macros(longlong param_1,code *param_2,undefined8 param_3)

{
  undefined8 uVar1;
  longlong *plVar2;
  undefined *puVar3;
  longlong *plVar4;
  
                    /* 0x35c4a0  1052  lex_enum_macros */
  plVar2 = *(longlong **)(*(longlong *)(param_1 + 0x288) + 8);
  plVar4 = (longlong *)*plVar2;
  if (plVar4 != plVar2) {
    do {
      puVar3 = &UNK_10198c24b;
      if (plVar4[7] != 0) {
        puVar3 = (undefined *)plVar4[6];
      }
      plVar2 = plVar4 + 2;
      if (0xf < (ulonglong)plVar4[5]) {
        plVar2 = (longlong *)*plVar2;
      }
      uVar1 = (*param_2)(plVar2,puVar3,(char)plVar4[9],*(undefined1 *)((longlong)plVar4 + 0x49),
                         param_3);
      if ((int)uVar1 != 0) {
        return uVar1;
      }
      plVar4 = (longlong *)*plVar4;
    } while (plVar4 != (longlong *)*(longlong *)(*(longlong *)(param_1 + 0x288) + 8));
  }
  return 0;
}

