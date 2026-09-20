// +[GCDAsyncUdpSocket hostFromSockaddr6:] @ 0x10022cbf0 size=0x7c
id __cdecl +[GCDAsyncUdpSocket hostFromSockaddr6:](id a1, SEL a2, const sockaddr_in6 *a3)
{
  char v4[46]; // [xsp+Ah] [xbp-36h] BYREF

  if ( !inet_ntop(30, &a3->sin6_addr, v4, 0x2Eu) )
    v4[0] = 0;
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSString stringWithCString:encoding:](&OBJC_CLASS___NSString, "stringWithCString:encoding:", v4, 1)));
}