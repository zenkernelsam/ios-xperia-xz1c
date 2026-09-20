// -[DLWDNSServer isDoH3] @ 0x100077ae0
bool __cdecl -[DLWDNSServer isDoH3](DLWDNSServer *self, SEL a2)
{
  _BOOL4 v3; // w0
  NSURL *v4; // x19
  NSString *v5; // x20
  unsigned __int8 v6; // w21

  v3 = -[DLWDNSServer isDoH](self, "isDoH");
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer URL](self, "URL"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](v4, "scheme"));
    v6 = -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("h3"));
    objc_release(v5);
    objc_release(v4);
    LOBYTE(v3) = v6;
  }
  return v3;
}
