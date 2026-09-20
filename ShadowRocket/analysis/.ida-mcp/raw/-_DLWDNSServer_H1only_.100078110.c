// -[DLWDNSServer H1only] @ 0x100078110
bool __cdecl -[DLWDNSServer H1only](DLWDNSServer *self, SEL a2)
{
  NSURL *v2; // x19
  NSString *v3; // x20
  unsigned __int8 v4; // w21

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer URL](self, "URL"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](v2, "scheme"));
  v4 = -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("http"));
  objc_release(v3);
  objc_release(v2);
  return v4;
}
