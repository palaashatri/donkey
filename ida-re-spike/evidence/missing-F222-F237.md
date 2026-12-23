
### F222. Ten more `ida.dll` exports: second idaplace_t batch
Decompiled from the saved project (`dll_idaplace_t__*.c`): more `idaplace_t` methods - `compare2` (aliases `compare`), `deserialize` `0x1000a5560`, `ending` `0x1000a5620`, `enter` `0x1000a5630`, `equals` `0x1000a5760`, `generate` `0x1000a5790`, `id` `0x1000a5980`, `leave` `0x1000a5990`, `makeplace` `0x1000a5a30`, `name` `0x1000a5a80`. The `idaplace_t` interface (address-based place class) is now covered alongside `hexplace_t` (F8/F218-F220).

### F223. Nine more `ida.dll` exports: third idaplace_t batch and IDC value getters
Decompiled from the saved project: `idaplace_t__next` `0x1000a5a90`, `prev` `0x1000a5ab0`, `print` `0x1000a5ad0`, `rebase` `0x1000a5ba0`, `serialize` `0x1000a5c10`, `toea` `0x100095900` (the `touval` export aliases `toea`); IDC value getters `idcv_float` `0x100346ae0`, `idcv_int64` `0x100346be0` (F157 family). The `idaplace_t` interface is covered end to end.

### F224. Nine more `ida.dll` exports: IDC value getters and IDT accessors
Decompiled from the saved project: `idcv_long` `0x100346ce0`, `idcv_num` `0x100346df0`, `idcv_object` `0x100346f70`, `idcv_string` `0x100346ff0` (F157/F223 family); IDT accessors `idt_count_entries` `0x100127380`, `idt_format_error` `0x10030ddc0`, `idt_get_by_ordinal` `0x10030de50`, `idt_get_initial` `0x10030de80`, `idt_get_next` `0x10030de90` - the reader side of `idt_open` used by F71 and F153.

### F225. Nine more `ida.dll` exports: TIL indexer and IEEE conversion
Decompiled from the saved project: the type-library indexer `indexer_get_subindex` `0x100150820`, `indexer_is_enabled` `0x100150890`, `indexer_match` `0x1001508c0`, `indexer_match_all` `0x100150990`, `indexer_match_all_async` `0x1001509c0`, `indexer_register_subindex` `0x100150ae0` (indexes type names across loaded TILs, F60/F190); `idt_open` `0x10030dea0`; and the floating-point conversions `ieee2cpu` `0x1001f3140`, `ieee_realcvt` `0x1000be7a0` (counterpart of F157's `cpu2ieee`).

### F226. Nine more `ida.dll` exports: instruction-level record creators
Decompiled from the saved project: `insn_add_cref` `0x1000b5190`, `insn_add_dref` `0x1000b51f0`, `insn_add_off_drefs` `0x1000b5370` (xref creation from a decoded instruction, F119); `insn_create_op_data` `0x1000be820`, `insn_create_stkvar` `0x1000be9a0`, `insn_get_next_byte` `0x1000be9d0`; `indexer_unregister_subindex` `0x100150b90`; `inform_idc_about_debthread` `0x10004c250`; `init_plain_idati` `0x100271540` (plain type-info base used before a TIL loads, F60).

### F227. Nine more `ida.dll` exports: installation hooks and caches
Decompiled from the saved project: `install_srclang_parser` `0x1002b4210` (F186/F211), `install_custom_argloc` `0x100260f60` (F151), `install_user_defined_prefix` `0x100051ef0`, `internal_register_place_class` `0x100103d20` (registers a `place_t` subclass - F8/F64/F218/F222); `insn_get_next_dword` `0x1000bea20`, `insn_get_next_word` `0x1000beaa0`, `insn_get_next_qword` `0x1000bea60`; `invalidate_cache_for_tlc` `0x100126dd0` (F158) and `invalidate_regfinder_cache` `0x101603de0` (F186's register-value cache).

### F228. Nine more `ida.dll` exports: predicates and cache invalidation
Decompiled from the saved project: `is_align_insn` `0x1000f1bb0`, `is_auto_enabled` `0x1000f1c90` (F144), `is_basic_block_end` `0x10024bb30` (F155), `is_bnot` `0x10007cda0`, `is_attached_custom_data_format` `0x1000a99a0` (F146), `is_c_keyword` `0x10035c410` (F161); `invoke_callbacks` `0x1000e5220` (the callback dispatch behind F220/F221), `invalidate_visea_cache` `0x10007cd60`, `invalidate_regfinder_xrefs_cache` `0x101603e80`.

### F229. Nine more `ida.dll` exports: instruction, character and debugger predicates
Decompiled from the saved project: `is_call_insn` `0x1001e7750`, `is_char` `0x10007cdd0`, `is_cp_graphical` `0x100425110` (F150), `is_custfmt` `0x10007ce80` (F146), `is_defarg` `0x10007cf30`, `is_debugger_memory` `0x1000c0b00`, `is_debugger_on` `0x1000c0b80` (F111), `is_diff_merge_mode` `0x100131ba0` (F107/F110), `is_ea_tryblks` `0x1002acce0` (F115/F214).

### F230. Nine more `ida.dll` exports: operand and function predicates
Decompiled from the saved project: `is_enum` `0x10007cf50`, `is_fltnum` `0x10007d000`, `is_invsign` `0x10007d1b0`, `is_forced_operand` `0x10007d0b0` (F200), `is_ident` `0x1000979f0` (the consumer of F94's `validate_name`), `is_func_locked` `0x1002241f0`, `is_indirect_jump_insn` `0x100224220`, `is_in_nlist` `0x100141490` (F206), `is_get_nlist_demangled_name_supported` `0x10004bf30` (F205).

### F231. Nine more `ida.dll` exports: address-state and operand predicates
Decompiled from the saved project: `is_loaded` `0x10007d1e0`, `is_mapped` `0x10007d460`, `is_manual` `0x10007d3b0`, `is_manual_insn` `0x1001e7790` (F204), `is_lzero` `0x10007d210` (F155), `is_numop` `0x10007d4c0`, `is_numop0` `0x10007d4e0`, `is_name_defined_locally` `0x100097b20` (F94), `is_main_thread` `0x1003b97c0` (F93).

### F232. Nine more `ida.dll` exports: operand, name and planning predicates
Decompiled from the saved project: `is_numop1` `0x10007d500`, `is_off` `0x10007d520` (the offset test used by F113's `get_item_refinfo`), `is_ordinal_name` `0x100261020`, `is_public_name` `0x100097b60` (F94), `is_planned_ea` `0x1000f1cd0`, `is_planned_proc` `0x1000f1d10` (F98/F144), `is_problem_present` `0x10011d570` (F76), `is_refresh_requested` `0x100285770`, `is_ret_insn` `0x100097b80`.

### F233. Nine more `ida.dll` exports: segment, stack and operand-state predicates
Decompiled from the saved project: `is_seg` `0x10007d5d0`, `is_segm_locked` `0x1000846b0`, `is_spec_ea` `0x1000846e0`, `is_spec_segm` `0x100084740` (used by F180's `apply_named_type`), `is_special_frame_member` `0x100256e50` (F128), `is_stkvar` `0x10007d680`, `is_stroff` `0x10007d730` (F212), `is_suspop` `0x10007d7e0`, `is_type_choosable` `0x100200660`.

### F234. Nine more `ida.dll` exports: name/encoding validity and text helpers
Decompiled from the saved project: `is_uname` `0x100097ba0` (F94), `is_valid_cp` `0x100097cd0`, `is_valid_typename` `0x100097e50` (F60), `is_valid_utf8` `0x1003b3080` (F215), `is_varsize_item` `0x10007d810` (F114), `is_weak_name` `0x100098130`, `iterate_func_chunks` `0x100224270` (F90), `itext` `0x10005d250` (F191), `jvalue_t_clear` `0x100362e60` (companion of F175's `serialize_json`).

### F235. Nine more `ida.dll` exports: lexer internals and JSON helpers
Decompiled from the saved project: the IDC/declaration lexer - `lex_get_token` `0x10035c5b0`, `lex_get_file_line` `0x10035c540`, `lex_define_macro` `0x10035c480`, `lex_enum_macros` `0x10035c4a0` (created by F158's `create_lexer`, used by F156's `compile_idc_text`); `l_compare2` `0x100138b10`, `l_equals` `0x100138b80` (F222 family), `leading_zero_important` `0x10007d840` (F155), `last_idcv_attr` `0x1003471a0` (F157), `jvalue_t_copy` `0x100362ff0` (F234).

### F236. Nine more `ida.dll` exports: lexer file/macro API and line arrays
Decompiled from the saved project: `lex_init_file` `0x10035c680`, `lex_term_file` `0x10035cbf0`, `lex_set_options` `0x10035cbe0`, `lex_print_token` `0x10035c8b0`, `lex_undefine_macro` `0x10035cc00` (completing the F235 lexer model); `lexcompare_tinfo` `0x1000e21e0` (F60/F156); the line-array container `linearray_t_ctr` `0x100138c10`, `linearray_t_beginning` `0x100138be0`, `linearray_t_copy_from` `0x100138c00` (the listing's line buffer, F191).

### F237. Nine more `ida.dll` exports: line-array navigation and misc
Decompiled from the saved project: more `linearray_t` methods - `linearray_t_down` `0x100138c30`, `linearray_t_up` `0x100138ce0`, `linearray_t_ending` `0x100138c70`, `linearray_t_set_place` `0x100138c90`, `linearray_t_dtr` `0x100138c40` (F236); `llong_scan` `0x1003b3b30` (F152 family) and `load_core_module` `0x1002fc610` (F47's plugin loader). `lochist_entry_t_serialize` resolves to the `_guard_check_icall` thunk and `lochist_t_back` to the shared default stub `0x1000b8570` documented in F64.
