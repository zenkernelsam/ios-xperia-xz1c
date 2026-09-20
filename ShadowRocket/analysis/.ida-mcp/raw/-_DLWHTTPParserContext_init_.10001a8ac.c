// -[DLWHTTPParserContext init] @ 0x10001a8ac
DLWHTTPParserContext *__cdecl -[DLWHTTPParserContext init](DLWHTTPParserContext *self, SEL a2)
{
  DLWHTTPParserContext *v2; // x0
  DLWHTTPParserContext *v3; // x19
  void *v4; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWHTTPParserContext;
  v2 = -[DLWHTTPParserContext init](&v6, "init");
  v3 = v2;
  if ( v2 )
  {
    llhttp_init(&v2->parser, 1, &unk_100718D28);
    v3->parser.data = v3;
    v4 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    -[DLWHTTPParserContext setModifications:](v3, "setModifications:", v4);
    objc_release(v4);
    -[DLWHTTPParserContext setCurrentHeaderRange:](v3, "setCurrentHeaderRange:", 0, 0);
  }
  return v3;
}
