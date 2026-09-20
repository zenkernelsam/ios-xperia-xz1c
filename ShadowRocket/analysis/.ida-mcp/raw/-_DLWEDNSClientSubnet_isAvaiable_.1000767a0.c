// -[DLWEDNSClientSubnet isAvaiable] @ 0x1000767a0
bool __cdecl -[DLWEDNSClientSubnet isAvaiable](DLWEDNSClientSubnet *self, SEL a2)
{
  NSData *v3; // x19
  bool v4; // w20
  NSData *v5; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWEDNSClientSubnet address](self, "address"));
  if ( v3 )
  {
    v4 = 1;
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWEDNSClientSubnet address6](self, "address6"));
    v4 = v5 != 0;
    objc_release(v5);
  }
  objc_release(v3);
  return v4;
}
