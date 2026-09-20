// +[GCDAsyncUdpSocket hostFromAddress:] @ 0x10022cc8c size=0x34
id __cdecl +[GCDAsyncUdpSocket hostFromAddress:](id a1, SEL a2, id a3)
{
  id v4; // [xsp+8h] [xbp-8h] BYREF

  v4 = 0;
  objc_msgSend(a1, "getHost:port:family:fromAddress:", &v4, 0, 0, a3);
  return objc_retainAutoreleaseReturnValue(v4);
}