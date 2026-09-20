// -[DLWHTTPMessage initWithMethod:URL:version:] @ 0x100039564
DLWHTTPMessage *__cdecl -[DLWHTTPMessage initWithMethod:URL:version:](
        DLWHTTPMessage *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  DLWHTTPMessage *v11; // x0
  DLWHTTPMessage *v12; // x22
  NSString *v13; // x0
  NSString *method; // x8
  NSString *v15; // x0
  NSString *version; // x8
  NSMutableData *v17; // x0
  NSMutableData *body; // x8
  __int64 v19; // x1
  __int64 v20; // x0
  NSMutableDictionary *headerFields; // x8
  objc_super v23; // [xsp+0h] [xbp-40h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v23.receiver = self;
  v23.super_class = (Class)&OBJC_CLASS___DLWHTTPMessage;
  v11 = -[DLWHTTPMessage init](&v23, "init");
  v12 = v11;
  if ( v11 )
  {
    v11->_isRequest = 1;
    v13 = (NSString *)objc_msgSend(v8, "copy");
    method = v12->_method;
    v12->_method = v13;
    objc_release(method);
    objc_storeStrong((id *)&v12->_URL, a4);
    v15 = (NSString *)objc_msgSend(v10, "copy");
    version = v12->_version;
    v12->_version = v15;
    objc_release(version);
    v17 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    body = v12->_body;
    v12->_body = v17;
    objc_release(body);
    v20 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v19);
    headerFields = v12->_headerFields;
    v12->_headerFields = (NSMutableDictionary *)v20;
    objc_release(headerFields);
    -[DLWHTTPMessage setupHTTPParser](v12, "setupHTTPParser");
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return v12;
}
