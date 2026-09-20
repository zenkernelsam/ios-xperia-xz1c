// -[DLWSudokuConfig parseMethodAndRecordOptions] @ 0x100114888
void __cdecl -[DLWSudokuConfig parseMethodAndRecordOptions](DLWSudokuConfig *self, SEL a2)
{
  __CFString *method; // x0
  __CFString *v4; // x20
  __int64 v5; // x2
  id v6; // x0
  void *v7; // x21
  int v8; // w0
  _BOOL8 v9; // x2

  if ( self->_method )
    method = (__CFString *)self->_method;
  else
    method = CFSTR("chacha20-poly1305");
  v4 = objc_retain(method);
  if ( ((unsigned int)-[__CFString isEqualToString:](v4, "isEqualToString:", CFSTR("chacha20-poly1305")) & 1) != 0
    || ((unsigned int)-[__CFString isEqualToString:](v4, "isEqualToString:", CFSTR("aes-128-gcm")) & 1) != 0 )
  {
    v5 = 1;
  }
  else
  {
    v5 = (__int64)-[__CFString isEqualToString:](v4, "isEqualToString:", CFSTR("none"));
  }
  -[DLWSudokuConfig setValidMethod:](self, "setValidMethod:", v5);
  wa_sudoku_normalize_padding(
    -[DLWSudokuConfig intValueForKey:fallback:](self, "intValueForKey:fallback:", CFSTR("padding-min"), 10),
    -[DLWSudokuConfig intValueForKey:fallback:](self, "intValueForKey:fallback:", CFSTR("padding-max"), 30),
    &self->_paddingMin,
    &self->_paddingMax);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig optionForKey:](self, "optionForKey:", CFSTR("enable-pure-downlink")));
  v7 = v6;
  if ( v6 )
  {
    v8 = sub_1001149A0(v6, 1);
    v9 = wa_sudoku_packed_downlink_from_enable_pure(v8);
  }
  else
  {
    v9 = 0;
  }
  -[DLWSudokuConfig setPackedDownlink:](self, "setPackedDownlink:", v9);
  objc_release(v7);
  objc_release(v4);
}
