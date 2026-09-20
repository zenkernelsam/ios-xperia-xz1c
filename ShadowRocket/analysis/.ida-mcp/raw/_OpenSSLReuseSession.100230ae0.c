// _OpenSSLReuseSession @ 0x100230ae0 size=0xf8
__int64 __fastcall OpenSSLReuseSession(__int64 *a1)
{
  __int64 v2; // x0
  __int64 v3; // x0
  NSString *v4; // x21
  NSString *v5; // x20
  id v6; // x21
  GCDSSLSessionCache *v7; // x23
  ssl_session_st *v8; // x22

  if ( a1 )
  {
    v2 = *a1;
    if ( v2 )
    {
      if ( !a1[3] )
      {
        v3 = sub_10035E0F0(v2, 0);
        if ( v3 )
        {
          v4 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v3));
          v5 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v4, "lowercaseString"));
          objc_release(v4);
          if ( v5 )
          {
            v6 = objc_retainAutoreleasedReturnValue((id)sub_100230BD8(v5, a1[8]));
            if ( v6 )
            {
              *((_BYTE *)a1 + 74) = 1;
              v7 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
              v8 = -[GCDSSLSessionCache sessionForKey:](v7, "sessionForKey:", v6);
              objc_release(v7);
              if ( v8 )
                sub_1003658B0(*a1, v8);
            }
            objc_release(v6);
          }
          objc_release(v5);
        }
      }
    }
  }
  return 0;
}