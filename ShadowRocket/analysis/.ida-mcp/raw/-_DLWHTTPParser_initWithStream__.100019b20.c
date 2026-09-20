// -[DLWHTTPParser initWithStream:] @ 0x100019b20
DLWHTTPParser *__cdecl -[DLWHTTPParser initWithStream:](DLWHTTPParser *self, SEL a2, id a3)
{
  id v5; // x19
  DLWHTTPParser *v6; // x0
  DLWHTTPParser *v7; // x20
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v5 = objc_retain(a3);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWHTTPParser;
  v6 = -[DLWHTTPParser init](&v9, "init");
  v7 = v6;
  if ( v6 )
  {
    objc_storeStrong((id *)&v6->_stream, a3);
    llhttp_init(&v7->hparser, 1, off_100718C60);
    llhttp_set_lenient_version(&v7->hparser, 1);
    llhttp_set_lenient_optional_lf_after_cr(&v7->hparser, 1);
    llhttp_set_lenient_optional_cr_before_lf(&v7->hparser, 1);
    v7->hparser.data = v7;
  }
  objc_release(v5);
  return v7;
}
