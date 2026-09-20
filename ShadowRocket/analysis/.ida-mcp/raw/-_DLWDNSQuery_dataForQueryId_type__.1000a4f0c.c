// -[DLWDNSQuery dataForQueryId:type:] @ 0x1000a4f0c
id __cdecl -[DLWDNSQuery dataForQueryId:type:](DLWDNSQuery *self, SEL a2, unsigned __int16 a3, unsigned __int16 *a4)
{
  int v5; // w21
  NSData *v7; // x22
  NSData *v8; // x0
  unsigned __int16 v9; // w21
  DLWDNSQuery *v10; // x0
  __int64 v11; // x2

  v5 = a3;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery payload](self, "payload"));
  objc_release(v7);
  if ( v7 )
  {
    if ( -[DLWDNSQuery queryId](self, "queryId") == v5 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery payload](self, "payload"));
      v9 = 255;
      if ( !a4 )
        return objc_autoreleaseReturnValue(v8);
      goto LABEL_15;
    }
LABEL_16:
    v8 = 0;
    return objc_autoreleaseReturnValue(v8);
  }
  if ( -[DLWDNSQuery supportsHTTPS](self, "supportsHTTPS") )
  {
    if ( -[DLWDNSQuery queryId](self, "queryId") != v5 )
      goto LABEL_16;
    v9 = 65;
    v10 = self;
    v11 = 65;
  }
  else if ( -[DLWDNSQuery otherId](self, "otherId") == v5
         && (-[DLWDNSQuery supportsIPv6](self, "supportsIPv6") || -[DLWDNSQuery supportsIP4P](self, "supportsIP4P")) )
  {
    v9 = 28;
    v10 = self;
    v11 = 28;
  }
  else
  {
    if ( -[DLWDNSQuery queryId](self, "queryId") != v5 )
      goto LABEL_16;
    v9 = 1;
    v10 = self;
    v11 = 1;
  }
  v8 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWDNSQuery questionWithType:](v10, "questionWithType:", v11));
  if ( a4 )
LABEL_15:
    *a4 = v9;
  return objc_autoreleaseReturnValue(v8);
}
