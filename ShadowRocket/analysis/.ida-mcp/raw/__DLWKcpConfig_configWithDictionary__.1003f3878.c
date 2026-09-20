// +[DLWKcpConfig configWithDictionary:] @ 0x1003f3878
id __cdecl +[DLWKcpConfig configWithDictionary:](id a1, SEL a2, id a3)
{
  id v3; // x20
  DLWKcpConfig *v4; // x19
  NSString *v5; // x20
  NSUInteger v6; // x21
  NSString *v7; // x20
  NSUInteger v8; // x21
  NSString *v9; // x20
  NSUInteger v10; // x21
  _QWORD v12[4]; // [xsp+8h] [xbp-48h] BYREF
  id v13; // [xsp+28h] [xbp-28h]

  v3 = objc_retain(a3);
  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_1003F39F4;
  v12[3] = &unk_100719130;
  v4 = objc_retain(+[DLWKcpConfig new](&OBJC_CLASS___DLWKcpConfig, "new"));
  v13 = v4;
  objc_msgSend(v3, "enumerateKeysAndObjectsUsingBlock:", v12);
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWKcpConfig mode](v4, "mode"));
  v6 = -[NSString length](v5, "length");
  objc_release(v5);
  if ( !v6 )
    -[DLWKcpConfig setMode:](v4, "setMode:", CFSTR("fast"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWKcpConfig crypt](v4, "crypt"));
  v8 = -[NSString length](v7, "length");
  objc_release(v7);
  if ( !v8 )
    -[DLWKcpConfig setCrypt:](v4, "setCrypt:", CFSTR("aes"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWKcpConfig key](v4, "key"));
  v10 = -[NSString length](v9, "length");
  objc_release(v9);
  if ( !v10 )
    -[DLWKcpConfig setKey:](v4, "setKey:", CFSTR("it's a secrect"));
  if ( -[DLWKcpConfig keepalive](v4, "keepalive") <= 4 )
    -[DLWKcpConfig setKeepalive:](v4, "setKeepalive:", 5);
  if ( -[DLWKcpConfig smuxver](v4, "smuxver") != 2 )
    -[DLWKcpConfig setSmuxver:](v4, "setSmuxver:", 1);
  objc_release(v13);
  return objc_autoreleaseReturnValue(v4);
}
