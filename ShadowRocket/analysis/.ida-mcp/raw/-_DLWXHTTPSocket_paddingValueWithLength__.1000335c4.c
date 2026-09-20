// -[DLWXHTTPSocket paddingValueWithLength:] @ 0x1000335c4
id __cdecl -[DLWXHTTPSocket paddingValueWithLength:](DLWXHTTPSocket *self, SEL a2, unsigned int a3)
{
  DLWXHTTPConfig *v4; // x20
  NSString *v5; // x21
  unsigned int v6; // w22
  _BYTE *v7; // x0
  _BYTE *v8; // x20
  __int64 v9; // x10
  _BYTE *v10; // x11
  __CFString *v11; // x0

  if ( a3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingMethod](v4, "xPaddingMethod"));
    v6 = -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("tokenish"));
    objc_release(v5);
    objc_release(v4);
    v7 = malloc(a3);
    v8 = v7;
    if ( v6 )
    {
      if ( v7 )
      {
        arc4random_buf(v7, a3);
        v9 = a3;
        v10 = v8;
        do
        {
          *v10 = a0123456789abcd_4[(unsigned __int8)(*v10
                                                   - 62 * ((unsigned int)(133 * ((unsigned __int8)*v10 >> 1)) >> 12))];
          ++v10;
          --v9;
        }
        while ( v9 );
        goto LABEL_11;
      }
    }
    else if ( v7 )
    {
      memset(v7, 88, a3);
LABEL_11:
      v11 = (__CFString *)objc_msgSend(
                            objc_alloc((Class)&OBJC_CLASS___NSString),
                            "initWithBytesNoCopy:length:encoding:freeWhenDone:",
                            v8,
                            a3,
                            1,
                            1);
      return objc_autoreleaseReturnValue(v11);
    }
    v11 = &stru_100735290;
    return objc_autoreleaseReturnValue(v11);
  }
  v11 = &stru_100735290;
  return objc_autoreleaseReturnValue(v11);
}
