// +[GCDAsyncUdpSocket portFromAddress:] @ 0x10022ccc0 size=0x34
unsigned __int16 __cdecl +[GCDAsyncUdpSocket portFromAddress:](id a1, SEL a2, id a3)
{
  unsigned __int16 v4; // [xsp+Eh] [xbp-2h] BYREF

  v4 = 0;
  objc_msgSend(a1, "getHost:port:family:fromAddress:", 0, &v4, 0, a3);
  return v4;
}