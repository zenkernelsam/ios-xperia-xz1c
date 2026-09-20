// -[DLWHTTPMessage messageData] @ 0x100039ee8
id __cdecl -[DLWHTTPMessage messageData](DLWHTTPMessage *self, SEL a2)
{
  void *v3; // x20
  NSString *v4; // x0
  NSString *v5; // x21
  NSString *v6; // x19
  const __CFString *method; // x8
  NSString *v8; // x0
  NSString *statusLine; // x0
  NSString *v10; // x0
  NSString *v11; // x19
  __int64 v12; // x19
  void *v13; // x26
  void *v14; // x19
  void *v15; // x27
  void *v16; // x28
  void *v17; // x0
  void *v18; // x19
  __int64 v19; // x23
  void *i; // x24
  __int64 v21; // x21
  void *v22; // x22
  NSData *errData; // x0
  void *v24; // x19
  DLWHTTPMessage *v26; // [xsp+18h] [xbp-208h]
  id obj; // [xsp+20h] [xbp-200h]
  __int64 v28; // [xsp+28h] [xbp-1F8h]
  void *v29; // [xsp+30h] [xbp-1F0h]
  __int64 v30; // [xsp+38h] [xbp-1E8h]
  __int128 v31; // [xsp+40h] [xbp-1E0h] BYREF
  __int128 v32; // [xsp+50h] [xbp-1D0h]
  __int128 v33; // [xsp+60h] [xbp-1C0h]
  __int128 v34; // [xsp+70h] [xbp-1B0h]
  __int128 v35; // [xsp+80h] [xbp-1A0h] BYREF
  __int128 v36; // [xsp+90h] [xbp-190h]
  __int128 v37; // [xsp+A0h] [xbp-180h]
  __int128 v38; // [xsp+B0h] [xbp-170h]
  _BYTE v39[128]; // [xsp+C0h] [xbp-160h] BYREF
  _BYTE v40[128]; // [xsp+140h] [xbp-E0h] BYREF

  if ( !self->_location && !self->_version && !self->_method )
    return objc_autoreleaseReturnValue(objc_retain(self->_errData));
  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
  if ( self->_isRequest )
  {
    v4 = objc_retain(self->_URL);
    v5 = v4;
    if ( (self->_uparser.field_set & 8) != 0 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[NSString substringFromIndex:](v4, "substringFromIndex:", self->_uparser.field_data[3].off));
      objc_release(v5);
      v5 = v6;
    }
    method = CFSTR("GET");
    if ( self->_method )
      method = (const __CFString *)self->_method;
    v8 = +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%@ %@ %@\r\n"),
           method,
           v5,
           self->_version);
  }
  else
  {
    statusLine = self->_statusLine;
    if ( statusLine )
      v10 = objc_retain(statusLine);
    else
      v10 = (NSString *)objc_retainAutoreleasedReturnValue(
                          +[NSHTTPURLResponse httpMessageDescriptionForResponseCode:](
                            &OBJC_CLASS___NSHTTPURLResponse,
                            "httpMessageDescriptionForResponseCode:",
                            self->_statusCode));
    v5 = v10;
    v8 = +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%@ %ld %@\r\n"),
           self->_version,
           self->_statusCode,
           v10);
  }
  v11 = objc_retainAutoreleasedReturnValue(v8);
  objc_msgSend(v3, "appendString:", v11);
  objc_release(v11);
  objc_release(v5);
  v37 = 0u;
  v38 = 0u;
  v35 = 0u;
  v36 = 0u;
  v26 = self;
  obj = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectEnumerator](self->_headerFields, "objectEnumerator"));
  v29 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v35, v40, 16);
  if ( v29 )
  {
    v28 = *(_QWORD *)v36;
    do
    {
      v12 = 0;
      do
      {
        if ( *(_QWORD *)v36 != v28 )
          objc_enumerationMutation(obj);
        v30 = v12;
        v13 = *(void **)(*((_QWORD *)&v35 + 1) + 8 * v12);
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
        v15 = objc_msgSend(v14, "caseInsensitiveCompare:", CFSTR("Set-Cookie"));
        objc_release(v14);
        v33 = 0u;
        v34 = 0u;
        v31 = 0u;
        v32 = 0u;
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "values"));
        v17 = objc_msgSend(v16, "countByEnumeratingWithState:objects:count:", &v31, v39, 16);
        if ( v17 )
        {
          v18 = v17;
          v19 = *(_QWORD *)v32;
          do
          {
            for ( i = 0; i != v18; i = (char *)i + 1 )
            {
              if ( *(_QWORD *)v32 != v19 )
                objc_enumerationMutation(v16);
              v21 = *(_QWORD *)(*((_QWORD *)&v31 + 1) + 8LL * (_QWORD)i);
              if ( v15 )
              {
                v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
                objc_msgSend(v3, "appendString:", v22);
                objc_release(v22);
                objc_msgSend(v3, "appendBytes:length:", ": ", 2);
                objc_msgSend(v3, "appendString:", v21);
                objc_msgSend(v3, "appendBytes:length:", "\r\n", 2);
              }
              else
              {
                objc_msgSend(v3, "appendSetCookieString:", *(_QWORD *)(*((_QWORD *)&v31 + 1) + 8LL * (_QWORD)i));
              }
            }
            v18 = objc_msgSend(v16, "countByEnumeratingWithState:objects:count:", &v31, v39, 16);
          }
          while ( v18 );
        }
        objc_release(v16);
        v12 = v30 + 1;
      }
      while ( (void *)(v30 + 1) != v29 );
      v29 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v35, v40, 16);
    }
    while ( v29 );
  }
  objc_release(obj);
  objc_msgSend(v3, "appendBytes:length:", "\r\n", 2);
  if ( -[NSMutableData length](v26->_body, "length") )
    objc_msgSend(v3, "appendData:", v26->_body);
  if ( v26->_errData )
  {
    objc_msgSend(v3, "appendData:");
    errData = v26->_errData;
    v26->_errData = 0;
    objc_release(errData);
  }
  v24 = objc_msgSend(v3, "copy");
  objc_release(v3);
  return objc_autoreleaseReturnValue(v24);
}
