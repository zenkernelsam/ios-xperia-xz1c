// -[DLWServer supportsIPOnly] @ 0x100065774
bool __cdecl -[DLWServer supportsIPOnly](DLWServer *self, SEL a2)
{
  NSString *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v3 = -[NSString isEqualToString:](v2, "isEqualToString:", CFSTR("TrustTunnel"));
  objc_release(v2);
  return v3;
}
