// -[DLWEDNSClientSubnet supportsType:] @ 0x100076800
bool __cdecl -[DLWEDNSClientSubnet supportsType:](DLWEDNSClientSubnet *self, SEL a2, unsigned __int16 a3)
{
  NSData *v4; // x0
  NSData *v5; // x19
  bool v6; // w20
  NSData *v7; // x0

  if ( a3 == 28 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWEDNSClientSubnet address6](self, "address6"));
    goto LABEL_5;
  }
  if ( a3 == 1 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWEDNSClientSubnet address](self, "address"));
LABEL_5:
    v5 = v4;
    v6 = v4 != 0;
    goto LABEL_9;
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWEDNSClientSubnet address](self, "address"));
  if ( v5 )
  {
    v6 = 1;
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWEDNSClientSubnet address6](self, "address6"));
    v6 = v7 != 0;
    objc_release(v7);
  }
LABEL_9:
  objc_release(v5);
  return v6;
}
