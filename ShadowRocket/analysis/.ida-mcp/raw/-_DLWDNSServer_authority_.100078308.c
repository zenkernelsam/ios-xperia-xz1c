// -[DLWDNSServer authority] @ 0x100078308
id __cdecl -[DLWDNSServer authority](DLWDNSServer *self, SEL a2)
{
  NSString *authority; // x0
  id v5; // x20
  NSURL *v6; // x22
  NSNumber *v7; // x23
  unsigned __int16 v8; // w21
  NSString *v9; // x0
  NSString *v10; // x0
  NSString *v11; // x8
  NSString *v12; // x19
  __int64 v13; // [xsp+8h] [xbp-38h]

  authority = self->_authority;
  if ( authority )
    return objc_autoreleaseReturnValue(objc_retain(authority));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer peer](self, "peer"));
  if ( (unsigned int)objc_msgSend(v5, "isValidIp6Address") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer URL](self, "URL"));
    v7 = objc_retainAutoreleasedReturnValue(-[NSURL port](v6, "port"));
    v8 = (unsigned __int16)-[NSNumber intValue](v7, "intValue");
    objc_release(v7);
    objc_release(v6);
    if ( v8 && v8 != 443 )
      v9 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]:%hu"), v5, v8);
    else
      v9 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), v5, v13);
    v10 = objc_retainAutoreleasedReturnValue(v9);
  }
  else
  {
    v10 = (NSString *)objc_retain(v5);
  }
  v11 = self->_authority;
  self->_authority = v10;
  objc_release(v11);
  v12 = objc_retain(self->_authority);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v12);
}
