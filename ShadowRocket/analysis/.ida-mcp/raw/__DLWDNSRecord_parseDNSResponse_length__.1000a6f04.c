// +[DLWDNSRecord parseDNSResponse:length:] @ 0x1000a6f04
id __cdecl +[DLWDNSRecord parseDNSResponse:length:](id a1, SEL a2, const void *a3, unsigned __int64 a4)
{
  __int64 v4; // x1
  int v5; // w22
  void *v6; // x19
  int v7; // w20
  int v9; // w0
  NSString *v10; // x21
  void *v11; // x20
  res_9_ns_msg v13; // [xsp+0h] [xbp-4E0h] BYREF
  char v14[16]; // [xsp+50h] [xbp-490h] BYREF
  _WORD v15[15]; // [xsp+60h] [xbp-480h] BYREF
  res_9_ns_rr v16; // [xsp+80h] [xbp-460h] BYREF

  if ( res_9_ns_initparse((const u_char *)a3, a4, &v13) < 0 )
    return objc_autoreleaseReturnValue(objc_retain(__NSArray0__));
  v5 = v13._counts[1];
  if ( !v13._counts[1] )
    return objc_autoreleaseReturnValue(objc_retain(__NSArray0__));
  *(_OWORD *)v14 = 0u;
  memset(v15, 0, sizeof(v15));
  v6 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v4);
  v7 = 0;
  do
  {
    if ( !res_9_ns_parserr(&v13, ns_s_an, v7, &v16) && (v16.type == 28 || v16.type == 1) )
    {
      v9 = v16.type == 1 ? 2 : 30;
      if ( inet_ntop(v9, v16.rdata, v14, 0x2Eu) )
      {
        v10 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v14));
        if ( v10 )
          objc_msgSend(v6, "addObject:", v10);
        objc_release(v10);
      }
    }
    ++v7;
  }
  while ( v5 != v7 );
  v11 = objc_msgSend(v6, "copy");
  objc_release(v6);
  return objc_autoreleaseReturnValue(v11);
}
