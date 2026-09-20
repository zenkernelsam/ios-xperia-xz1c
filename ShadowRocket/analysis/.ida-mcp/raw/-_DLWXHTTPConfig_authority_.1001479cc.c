// -[DLWXHTTPConfig authority] @ 0x1001479cc
NSString *__cdecl -[DLWXHTTPConfig authority](DLWXHTTPConfig *self, SEL a2)
{
  NSString *authority; // x0
  NSString *v5; // x20
  __int64 v6; // x0
  NSString *v7; // x0
  NSString *v8; // x0
  NSString *v9; // x8
  NSString *v10; // x19
  __int64 v11; // [xsp+8h] [xbp-18h]

  authority = self->_authority;
  if ( authority )
    return objc_autoreleaseReturnValue(objc_retain(authority));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig host](self, "host"));
  if ( -[NSString isValidIp6Address](v5, "isValidIp6Address") )
  {
    v6 = -[DLWXHTTPConfig port](self, "port");
    if ( (_DWORD)v6 && (_DWORD)v6 != 443 )
      v7 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]:%hu"), v5, v6);
    else
      v7 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), v5, v11);
    v8 = objc_retainAutoreleasedReturnValue(v7);
  }
  else
  {
    v8 = objc_retain(v5);
  }
  v9 = self->_authority;
  self->_authority = v8;
  objc_release(v9);
  v10 = objc_retain(self->_authority);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v10);
}
