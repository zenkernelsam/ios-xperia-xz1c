// -[DLWDNSServer scheme] @ 0x100078230
id __cdecl -[DLWDNSServer scheme](DLWDNSServer *self, SEL a2)
{
  NSURL *v2; // x19
  __CFString *v3; // x0
  __CFString *v4; // x20
  __CFString *v5; // x21
  __CFString *v6; // x0

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer URL](self, "URL"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](v2, "scheme"));
  v4 = v3;
  if ( v3 )
    v5 = v3;
  else
    v5 = CFSTR("http");
  v6 = objc_retainAutoreleaseReturnValue(v5);
  objc_release(v4);
  objc_release(v2);
  return v5;
}
