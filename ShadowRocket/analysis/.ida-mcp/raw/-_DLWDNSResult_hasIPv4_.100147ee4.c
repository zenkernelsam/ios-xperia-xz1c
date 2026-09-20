// -[DLWDNSResult hasIPv4] @ 0x100147ee4
bool __cdecl -[DLWDNSResult hasIPv4](DLWDNSResult *self, SEL a2)
{
  NSString *v2; // x0
  bool v3; // w19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ip4](self, "ip4"));
  v3 = v2 != 0;
  objc_release(v2);
  return v3;
}
