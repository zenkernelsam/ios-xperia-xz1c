// -[DLWDNSServer H3only] @ 0x1000780ac
bool __cdecl -[DLWDNSServer H3only](DLWDNSServer *self, SEL a2)
{
  NSURL *v2; // x19
  NSString *v3; // x20
  unsigned __int8 v4; // w21

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer URL](self, "URL"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](v2, "scheme"));
  v4 = -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("h3"));
  objc_release(v3);
  objc_release(v2);
  return v4;
}
