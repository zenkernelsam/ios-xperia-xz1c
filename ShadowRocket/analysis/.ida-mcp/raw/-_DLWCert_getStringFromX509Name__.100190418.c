// -[DLWCert getStringFromX509Name:] @ 0x100190418
id __cdecl -[DLWCert getStringFromX509Name:](DLWCert *self, SEL a2, X509_name_st *a3)
{
  __int64 v4; // x0
  NSString *v5; // x0

  if ( !a3 )
    return objc_autoreleaseReturnValue(0);
  v4 = sub_100305EB0(a3, 13, 0xFFFFFFFFLL);
  v5 = (NSString *)sub_100305DEC(a3, v4);
  if ( v5 )
  {
    v5 = (NSString *)sub_100305DB4(v5);
    if ( v5 )
      v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", sub_1002537C0(v5)));
  }
  return objc_autoreleaseReturnValue(v5);
}
