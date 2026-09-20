// +[NSString stringWithIpAddr:] @ 0x1000b8124
NSString *__cdecl +[NSString stringWithIpAddr:](id a1, SEL a2, ip_addr *a3)
{
  ip_addr *v3; // x1
  int v4; // w0
  socklen_t v5; // w3
  char v7[46]; // [xsp+Ah] [xbp-36h] BYREF

  v3 = a3;
  if ( a3->type != 6 )
  {
    if ( a3->type )
      return (NSString *)objc_autoreleaseReturnValue(&stru_100735290);
    goto LABEL_3;
  }
  if ( !a3->u_addr.ip6.addr[0] && !a3->u_addr.ip6.addr[1] && a3->u_addr.ip6.addr[2] == -65536 )
  {
    v3 = (ip_addr *)(&a3->u_addr.ip4 + 3);
LABEL_3:
    v4 = 2;
    v5 = 16;
    goto LABEL_9;
  }
  v4 = 30;
  v5 = 46;
LABEL_9:
  if ( inet_ntop(v4, v3, v7, v5) )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v7)));
  return (NSString *)objc_autoreleaseReturnValue(&stru_100735290);
}
