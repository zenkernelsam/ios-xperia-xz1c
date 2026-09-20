// +[DLWDNSRecord AAAADNSRequest:] @ 0x1000a7070
id __cdecl +[DLWDNSRecord AAAADNSRequest:](id a1, SEL a2, id a3)
{
  return objc_msgSend(a1, "DNSRequest:IPv6:", a3, 1);
}
