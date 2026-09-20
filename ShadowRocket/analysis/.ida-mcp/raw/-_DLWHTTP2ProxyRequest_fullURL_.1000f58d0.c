// -[DLWHTTP2ProxyRequest fullURL] @ 0x1000f58d0
NSString *__cdecl -[DLWHTTP2ProxyRequest fullURL](DLWHTTP2ProxyRequest *self, SEL a2)
{
  NSString *fullURL; // x0
  __CFString *v4; // x0
  __CFString *v5; // x20
  __CFString *v6; // x21
  __CFString *v7; // x0
  __CFString *v8; // x20
  __CFString *v9; // x22
  __CFString *v10; // x0
  __CFString *v11; // x20
  __CFString *v12; // x23
  NSString *v13; // x20
  NSString *v14; // x0

  fullURL = self->_fullURL;
  if ( !fullURL )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest scheme](self, "scheme"));
    v5 = v4;
    if ( !v4 )
      v4 = CFSTR("https");
    v6 = objc_retain(v4);
    objc_release(v5);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest authority](self, "authority"));
    v8 = v7;
    if ( !v7 )
      v7 = &stru_100735290;
    v9 = objc_retain(v7);
    objc_release(v8);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest path](self, "path"));
    v11 = v10;
    if ( !v10 )
      v10 = CFSTR("/");
    v12 = objc_retain(v10);
    objc_release(v11);
    v13 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@://%@%@"), v6, v9, v12));
    objc_release(v12);
    objc_release(v6);
    v14 = self->_fullURL;
    self->_fullURL = v13;
    objc_release(v14);
    objc_release(v9);
    fullURL = self->_fullURL;
  }
  return objc_retainAutoreleaseReturnValue(fullURL);
}
