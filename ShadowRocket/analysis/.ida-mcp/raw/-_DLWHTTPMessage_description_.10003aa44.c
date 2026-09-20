// -[DLWHTTPMessage description] @ 0x10003aa44
id __cdecl -[DLWHTTPMessage description](DLWHTTPMessage *self, SEL a2)
{
  void *v3; // x19
  objc_class *v4; // x0
  NSString *v5; // x0
  NSString *v6; // x21
  const __CFString *v7; // x8
  NSString *version; // x8
  void *v9; // x21
  void *v10; // x0
  void *v11; // x23
  __int64 v12; // x24
  void *v13; // x25
  __int128 v15; // [xsp+20h] [xbp-110h] BYREF
  __int128 v16; // [xsp+30h] [xbp-100h]
  __int128 v17; // [xsp+40h] [xbp-F0h]
  __int128 v18; // [xsp+50h] [xbp-E0h]
  _BYTE v19[128]; // [xsp+68h] [xbp-C8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
  v4 = (objc_class *)objc_opt_class(self);
  v5 = objc_retainAutoreleasedReturnValue(NSStringFromClass(v4));
  v6 = v5;
  if ( self->_isRequest )
    v7 = CFSTR("YES");
  else
    v7 = CFSTR("NO");
  objc_msgSend(v3, "appendFormat:", CFSTR("<%@: %p> { isRequest: %@, "), v5, self, v7);
  objc_release(v6);
  version = self->_version;
  if ( self->_isRequest )
    objc_msgSend(v3, "appendFormat:", CFSTR("method: %@, URL: %@, version: %@, "), self->_method, self->_URL, version);
  else
    objc_msgSend(
      v3,
      "appendFormat:",
      CFSTR("statusCode: %ld, statusLine: %@, version: %@, "),
      self->_statusCode,
      self->_statusLine,
      version);
  objc_msgSend(v3, "appendString:", CFSTR("headers: {\n"));
  v17 = 0u;
  v18 = 0u;
  v15 = 0u;
  v16 = 0u;
  v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectEnumerator](self->_headerFields, "objectEnumerator"));
  v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
  if ( v10 )
  {
    v11 = v10;
    v12 = *(_QWORD *)v16;
    do
    {
      v13 = 0;
      do
      {
        if ( *(_QWORD *)v16 != v12 )
          objc_enumerationMutation(v9);
        objc_msgSend(v3, "appendFormat:", CFSTR("  %@,\n"), *(_QWORD *)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)v13));
        v13 = (char *)v13 + 1;
      }
      while ( v11 != v13 );
      v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
    }
    while ( v11 );
  }
  objc_release(v9);
  objc_msgSend(v3, "appendString:", CFSTR(" },\n"));
  objc_msgSend(v3, "appendFormat:", CFSTR(" bodyLength: %lu }"), -[NSMutableData length](self->_body, "length"));
  return objc_autoreleaseReturnValue(v3);
}
