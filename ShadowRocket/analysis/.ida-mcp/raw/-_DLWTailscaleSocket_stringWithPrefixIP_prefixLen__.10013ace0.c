// -[DLWTailscaleSocket stringWithPrefixIP:prefixLen:] @ 0x10013ace0
id __cdecl -[DLWTailscaleSocket stringWithPrefixIP:prefixLen:](
        DLWTailscaleSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int8 a4)
{
  unsigned int v4; // w20
  id v6; // x19
  __int64 v7; // x1
  int v8; // w0
  unsigned __int8 v9; // w8
  NSString *v10; // x20

  v4 = a4;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket stringWithIPAddress:](self, "stringWithIPAddress:"));
  if ( objc_msgSend(v6, "length") )
  {
    v8 = sub_100136A84(a3, v7);
    v9 = v4 - 96;
    if ( v4 <= 0x5F )
      v9 = 32;
    if ( !v8 )
      v9 = v4;
    v10 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@/%u"), v6, v9));
  }
  else
  {
    v10 = 0;
  }
  objc_release(v6);
  return objc_autoreleaseReturnValue(v10);
}
