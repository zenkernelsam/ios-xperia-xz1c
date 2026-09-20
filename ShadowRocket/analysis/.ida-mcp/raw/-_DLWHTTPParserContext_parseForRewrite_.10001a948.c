// -[DLWHTTPParserContext parseForRewrite] @ 0x10001a948
bool __cdecl -[DLWHTTPParserContext parseForRewrite](DLWHTTPParserContext *self, SEL a2)
{
  NSData *v3; // x21
  void *v4; // x20
  NSData *v5; // x22
  int v6; // w20
  _BOOL4 v7; // w8
  bool v8; // w19
  NSMutableArray *v9; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParserContext originalData](self, "originalData"));
  v4 = -[NSData bytes](objc_retainAutorelease(v3), "bytes");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParserContext originalData](self, "originalData"));
  v6 = llhttp_execute(&self->parser, v4, -[NSData length](v5, "length"));
  objc_release(v5);
  objc_release(v3);
  if ( v6 == 22 )
  {
    v7 = self->parser.method != 5;
  }
  else
  {
    v7 = 0;
    if ( !v6 )
    {
LABEL_6:
      v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParserContext modifications](self, "modifications"));
      v8 = -[NSMutableArray count](v9, "count") != 0;
      objc_release(v9);
      return v8;
    }
  }
  if ( v7 )
    goto LABEL_6;
  return 0;
}
