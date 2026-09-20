// -[DLWHTTPMessage initEmptyWithIsRequest:] @ 0x100039794
id __cdecl -[DLWHTTPMessage initEmptyWithIsRequest:](DLWHTTPMessage *self, SEL a2, bool a3)
{
  DLWHTTPMessage *v4; // x0
  DLWHTTPMessage *v5; // x19
  NSMutableData *v6; // x0
  NSMutableData *body; // x8
  __int64 v8; // x1
  __int64 v9; // x0
  NSMutableDictionary *headerFields; // x8
  objc_super v12; // [xsp+0h] [xbp-20h] BYREF

  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWHTTPMessage;
  v4 = -[DLWHTTPMessage init](&v12, "init");
  v5 = v4;
  if ( v4 )
  {
    v4->_isRequest = a3;
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    body = v5->_body;
    v5->_body = v6;
    objc_release(body);
    v9 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v8);
    headerFields = v5->_headerFields;
    v5->_headerFields = (NSMutableDictionary *)v9;
    objc_release(headerFields);
    -[DLWHTTPMessage setupHTTPParser](v5, "setupHTTPParser");
  }
  return v5;
}
