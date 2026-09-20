// -[DLWDNSResult hasBoth] @ 0x100147f18
bool __cdecl -[DLWDNSResult hasBoth](DLWDNSResult *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x0
  bool v5; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ip4](self, "ip4"));
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ip6](self, "ip6"));
    v5 = v4 != 0;
    objc_release(v4);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v3);
  return v5;
}
