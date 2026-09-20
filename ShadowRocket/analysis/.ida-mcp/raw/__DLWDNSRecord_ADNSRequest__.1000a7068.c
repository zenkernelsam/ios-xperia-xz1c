// +[DLWDNSRecord ADNSRequest:] @ 0x1000a7068
id __cdecl +[DLWDNSRecord ADNSRequest:](id a1, SEL a2, id a3)
{
  return objc_msgSend(a1, "DNSRequest:IPv6:", a3, 0);
}
