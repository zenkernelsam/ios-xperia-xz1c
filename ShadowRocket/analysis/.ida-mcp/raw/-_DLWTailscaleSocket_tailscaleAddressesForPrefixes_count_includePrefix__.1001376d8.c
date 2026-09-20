// -[DLWTailscaleSocket tailscaleAddressesForPrefixes:count:includePrefix:] @ 0x1001376d8
id __cdecl -[DLWTailscaleSocket tailscaleAddressesForPrefixes:count:includePrefix:](
        DLWTailscaleSocket *self,
        SEL a2,
        const void *a3,
        int a4,
        bool a5)
{
  _BOOL4 v5; // w19
  unsigned __int8 *v6; // x20
  __int64 v8; // x23
  __int64 v9; // x1
  NSMutableArray *v10; // x22
  id v11; // x0
  int v12; // w0
  int v13; // w8
  void *v14; // x24

  if ( a3 && a4 > 0 )
  {
    v5 = a5;
    v6 = (unsigned __int8 *)a3;
    v8 = (unsigned int)a4;
    v10 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", (unsigned int)a4));
    while ( !v5 )
    {
      v12 = sub_100136A84(v6, v9);
      v13 = v6[16];
      if ( v12 )
      {
        if ( v13 == 32 )
          goto LABEL_10;
      }
      else if ( v13 == 128 )
      {
LABEL_10:
        v11 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket stringWithIPAddress:](self, "stringWithIPAddress:", v6));
        goto LABEL_11;
      }
      v14 = 0;
LABEL_12:
      if ( objc_msgSend(v14, "length") )
        -[NSMutableArray addObject:](v10, "addObject:", v14);
      objc_release(v14);
      v6 += 17;
      if ( !--v8 )
        return objc_autoreleaseReturnValue(v10);
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket stringWithPrefixIP:prefixLen:](self, "stringWithPrefixIP:prefixLen:", v6, v6[16]));
LABEL_11:
    v14 = v11;
    goto LABEL_12;
  }
  v10 = (NSMutableArray *)objc_retain(__NSArray0__);
  return objc_autoreleaseReturnValue(v10);
}
