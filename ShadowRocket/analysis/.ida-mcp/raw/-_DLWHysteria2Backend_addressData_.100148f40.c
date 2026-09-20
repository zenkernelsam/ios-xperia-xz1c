// -[DLWHysteria2Backend addressData] @ 0x100148f40 size=0x100
NSData *__cdecl -[DLWHysteria2Backend addressData](DLWHysteria2Backend *self, SEL a2)
{
  NSData *addressData; // x0
  NSString *v4; // x20
  unsigned int v5; // w21
  NSString *v6; // x22
  __int64 v7; // x0
  const __CFString *v8; // x2
  NSString *v9; // x20
  NSData *v10; // x0
  NSData *v11; // x8

  addressData = self->_addressData;
  if ( !addressData )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
    v5 = -[NSString containsString:](v4, "containsString:", CFSTR(":"));
    objc_release(v4);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
    v7 = -[DLWBackend port](self, "port");
    if ( v5 )
      v8 = CFSTR("[%@]:%hu");
    else
      v8 = CFSTR("%@:%hu");
    v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", v8, v6, v7));
    objc_release(v6);
    v10 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v9, "dataUsingEncoding:", 4));
    v11 = self->_addressData;
    self->_addressData = v10;
    objc_release(v11);
    objc_release(v9);
    addressData = self->_addressData;
  }
  return objc_autoreleaseReturnValue(objc_retain(addressData));
}