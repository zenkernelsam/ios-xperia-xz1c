// -[DLWDNSServer isValid] @ 0x100077a64
bool __cdecl -[DLWDNSServer isValid](DLWDNSServer *self, SEL a2)
{
  NSURL *v3; // x19
  bool v4; // w20
  NSString *v5; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer URL](self, "URL"));
  if ( v3 )
  {
    v4 = 1;
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
    v4 = v5 != 0;
    objc_release(v5);
  }
  objc_release(v3);
  return v4;
}
