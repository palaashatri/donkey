// requested: is_manual_insn
// resolved: is_manual_insn @ 1001e7790


uint is_manual_insn(void)

{
  uint uVar1;
  
                    /* 0x1e7790  1009  is_manual_insn */
  uVar1 = get_aflags();
  return CONCAT31((uint3)(uVar1 >> 0xd),(char)(uVar1 >> 5)) & 0xffffff01;
}

