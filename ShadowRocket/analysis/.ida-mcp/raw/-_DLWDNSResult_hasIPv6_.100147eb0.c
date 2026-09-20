// -[DLWDNSResult hasIPv6] @ 0x100147eb0
bool __cdecl -[DLWDNSResult hasIPv6](DLWDNSResult *self, SEL a2)
{
  NSString *v2; // x0
  bool v3; // w19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ip6](self, "ip6"));
  v3 = v2 != 0;
  objc_release(v2);
  return v3;
}
