// +[DLWDNSQuery queryWithDelegate:host:] @ 0x1000a39b8
id __cdecl +[DLWDNSQuery queryWithDelegate:host:](id a1, SEL a2, id a3, id a4)
{
  return objc_msgSend(a3, "DNSQueryForQueryKey:", a4);
}
