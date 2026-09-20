// -[DLWDNSServer HTTPS] @ 0x100078174
bool __cdecl -[DLWDNSServer HTTPS](DLWDNSServer *self, SEL a2)
{
  NSURL *v3; // x19
  NSString *v4; // x20
  unsigned __int8 v5; // w21
  NSURL *v6; // x22
  NSString *v7; // x23

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer URL](self, "URL"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](v3, "scheme"));
  if ( -[NSString isEqualToString:](v4, "isEqualToString:", CFSTR("https")) )
  {
    v5 = 1;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer URL](self, "URL"));
    v7 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](v6, "scheme"));
    v5 = -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("h2"));
    objc_release(v7);
    objc_release(v6);
  }
  objc_release(v4);
  objc_release(v3);
  return v5;
}