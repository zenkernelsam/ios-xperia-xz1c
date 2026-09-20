// -[DLWTailscaleTunnel normalizedControlURL:] @ 0x10013c580 size=0xd4
id __cdecl -[DLWTailscaleTunnel normalizedControlURL:](DLWTailscaleTunnel *self, SEL a2, id a3)
{
  __CFString *v3; // x19
  NSURL *v4; // x20
  NSString *v5; // x21
  NSUInteger v6; // x22
  __CFString *v7; // x21
  __CFString *v8; // x20

  v3 = (__CFString *)objc_retainAutoreleasedReturnValue((id)sub_10013C654(a3, a2));
  if ( -[__CFString length](v3, "length") )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v3));
    v5 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](v4, "scheme"));
    v6 = -[NSString length](v5, "length");
    objc_release(v5);
    if ( !v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("https://"), "stringByAppendingString:", v3));
      objc_release(v3);
      v3 = v7;
    }
    v3 = objc_retain(v3);
    objc_release(v4);
    v8 = v3;
  }
  else
  {
    v8 = CFSTR("https://controlplane.tailscale.com");
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v8);
}