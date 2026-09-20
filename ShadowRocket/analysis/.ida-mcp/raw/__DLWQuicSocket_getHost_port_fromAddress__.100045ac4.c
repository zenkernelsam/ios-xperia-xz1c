// +[DLWQuicSocket getHost:port:fromAddress:] @ 0x100045ac4 size=0xc
bool __cdecl +[DLWQuicSocket getHost:port:fromAddress:](id a1, SEL a2, id *a3, unsigned __int16 *a4, id a5)
{
  return (unsigned __int8)objc_msgSend(a1, "getHost:port:family:fromAddress:", a3, a4, 0, a5);
}