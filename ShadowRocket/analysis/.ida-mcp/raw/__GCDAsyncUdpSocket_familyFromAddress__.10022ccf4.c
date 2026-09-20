// +[GCDAsyncUdpSocket familyFromAddress:] @ 0x10022ccf4 size=0x34
int __cdecl +[GCDAsyncUdpSocket familyFromAddress:](id a1, SEL a2, id a3)
{
  int v4; // [xsp+Ch] [xbp-4h] BYREF

  v4 = 0;
  objc_msgSend(a1, "getHost:port:family:fromAddress:", 0, 0, &v4, a3);
  return v4;
}