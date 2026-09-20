// -[DLWHTTPMessage initWithStatusCode:statusLine:version:] @ 0x100039690
DLWHTTPMessage *__cdecl -[DLWHTTPMessage initWithStatusCode:statusLine:version:](
        DLWHTTPMessage *self,
        SEL a2,
        signed __int64 a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  DLWHTTPMessage *v10; // x0
  DLWHTTPMessage *v11; // x21
  NSString *v12; // x0
  NSString *statusLine; // x8
  NSString *v14; // x0
  NSString *version; // x8
  NSMutableData *v16; // x0
  NSMutableData *body; // x8
  __int64 v18; // x1
  __int64 v19; // x0
  NSMutableDictionary *headerFields; // x8
  objc_super v22; // [xsp+0h] [xbp-30h] BYREF

  v8 = objc_retain(a4);
  v9 = objc_retain(a5);
  v22.receiver = self;
  v22.super_class = (Class)&OBJC_CLASS___DLWHTTPMessage;
  v10 = -[DLWHTTPMessage init](&v22, "init");
  v11 = v10;
  if ( v10 )
  {
    v10->_isRequest = 0;
    v10->_statusCode = a3;
    v12 = (NSString *)objc_msgSend(v8, "copy");
    statusLine = v11->_statusLine;
    v11->_statusLine = v12;
    objc_release(statusLine);
    v14 = (NSString *)objc_msgSend(v9, "copy");
    version = v11->_version;
    v11->_version = v14;
    objc_release(version);
    v16 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    body = v11->_body;
    v11->_body = v16;
    objc_release(body);
    v19 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v18);
    headerFields = v11->_headerFields;
    v11->_headerFields = (NSMutableDictionary *)v19;
    objc_release(headerFields);
    -[DLWHTTPMessage setupHTTPParser](v11, "setupHTTPParser");
  }
  objc_release(v9);
  objc_release(v8);
  return v11;
}
