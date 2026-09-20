// -[GCDAsyncSocket connectedUrlFromSocketUN:] @ 0x10021a130
id __cdecl -[GCDAsyncSocket connectedUrlFromSocketUN:](GCDAsyncSocket *self, SEL a2, int a3)
{
  socklen_t v5; // [xsp+8h] [xbp-88h] BYREF
  sockaddr v6; // [xsp+Eh] [xbp-82h] BYREF

  v5 = 106;
  if ( getpeername(a3, &v6, &v5) < 0 )
    return objc_autoreleaseReturnValue(0);
  else
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(objc_msgSend(-[GCDAsyncSocket class](self, "class"), "urlFromSockaddrUN:", &v6)));
}
