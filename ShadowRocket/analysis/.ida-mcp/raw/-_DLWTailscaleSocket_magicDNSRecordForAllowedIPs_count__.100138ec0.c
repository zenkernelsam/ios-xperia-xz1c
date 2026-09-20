// -[DLWTailscaleSocket magicDNSRecordForAllowedIPs:count:] @ 0x100138ec0
id __cdecl -[DLWTailscaleSocket magicDNSRecordForAllowedIPs:count:](
        DLWTailscaleSocket *self,
        SEL a2,
        const void *a3,
        int a4)
{
  void *v4; // x23
  unsigned __int8 *v5; // x21
  void *v7; // x19
  void *v8; // x20
  __int64 v9; // x23
  int v10; // w0
  int v11; // w8
  id v12; // x1
  void *v13; // x0
  id v14; // x1
  __int64 v15; // x1

  v4 = 0;
  if ( !a3 || a4 < 1 )
    return objc_autoreleaseReturnValue(v4);
  v5 = (unsigned __int8 *)a3;
  v7 = 0;
  v8 = 0;
  v9 = (unsigned int)a4;
  do
  {
    v10 = sub_100136A84(v5, a2);
    v11 = v5[16];
    if ( v10 )
    {
      if ( v11 != 32 )
        goto LABEL_10;
      v12 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket stringWithIPAddress:](self, "stringWithIPAddress:", v5));
      v13 = v7;
      v7 = v12;
    }
    else
    {
      if ( v11 != 128 )
        goto LABEL_10;
      v14 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket stringWithIPAddress:](self, "stringWithIPAddress:", v5));
      v13 = v8;
      v8 = v14;
    }
    objc_release(v13);
LABEL_10:
    v5 += 17;
    --v9;
  }
  while ( v9 );
  if ( objc_msgSend(v7, "length") || objc_msgSend(v8, "length") )
  {
    v4 = (void *)objc_opt_new(&OBJC_CLASS___DLWTailscaleMagicDNSRecord, v15);
    objc_msgSend(v4, "setIp4:", v7);
    objc_msgSend(v4, "setIp6:", v8);
  }
  else
  {
    v4 = 0;
  }
  objc_release(v8);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v4);
}
