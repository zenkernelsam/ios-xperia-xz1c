// -[DLWDNSResult hasAny] @ 0x100147f78
bool __cdecl -[DLWDNSResult hasAny](DLWDNSResult *self, SEL a2)
{
  NSString *v3; // x19
  bool v4; // w20
  NSString *v5; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ip4](self, "ip4"));
  if ( v3 )
  {
    v4 = 1;
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ip6](self, "ip6"));
    v4 = v5 != 0;
    objc_release(v5);
  }
  objc_release(v3);
  return v4;
}
