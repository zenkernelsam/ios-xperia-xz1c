// +[RouteTableManager formatRouteTable] @ 0x100245668
id __cdecl +[RouteTableManager formatRouteTable](id a1, SEL a2)
{
  size_t v2; // x20
  char *v3; // x0
  char *v4; // x19
  signed __int64 v5; // x21
  __CFString *v6; // x20
  unsigned __int16 *v7; // x22
  unsigned __int16 *v8; // x21
  size_t __size; // [xsp+8h] [xbp-48h] BYREF
  int v11[4]; // [xsp+10h] [xbp-40h] BYREF
  __int64 v12; // [xsp+20h] [xbp-30h]

  *(_OWORD *)v11 = xmmword_1005C9610;
  v12 = 7;
  if ( sysctl(v11, 6u, 0, &__size, 0, 0) < 0 )
    return objc_autoreleaseReturnValue(CFSTR("sysctl: net.route.0.0.dump estimate"));
  v2 = __size;
  v3 = (char *)malloc(__size);
  if ( !v3 )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("malloc(%lu)"), v2)));
  v4 = v3;
  if ( sysctl(v11, 6u, v3, &__size, 0, 0) < 0 )
  {
    free(v4);
    v6 = CFSTR("sysctl: net.route.0.0.dump");
  }
  else
  {
    v5 = __size;
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
    if ( v5 >= 1 )
    {
      v7 = (unsigned __int16 *)&v4[v5];
      v8 = (unsigned __int16 *)v4;
      do
      {
        np_rtentry(v6, v8);
        v8 = (unsigned __int16 *)((char *)v8 + *v8);
      }
      while ( v8 < v7 );
    }
    free(v4);
  }
  return objc_autoreleaseReturnValue(v6);
}
