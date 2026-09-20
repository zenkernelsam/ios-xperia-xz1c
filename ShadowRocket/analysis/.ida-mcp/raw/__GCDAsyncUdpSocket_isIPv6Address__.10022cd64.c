// +[GCDAsyncUdpSocket isIPv6Address:] @ 0x10022cd64 size=0x3c
bool __cdecl +[GCDAsyncUdpSocket isIPv6Address:](id a1, SEL a2, id a3)
{
  int v4; // [xsp+Ch] [xbp-4h] BYREF

  v4 = 0;
  objc_msgSend(a1, "getHost:port:family:fromAddress:", 0, 0, &v4, a3);
  return v4 == 30;
}