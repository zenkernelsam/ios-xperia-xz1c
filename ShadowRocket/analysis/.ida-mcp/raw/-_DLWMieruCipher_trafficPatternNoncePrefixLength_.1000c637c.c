// -[DLWMieruCipher trafficPatternNoncePrefixLength] @ 0x1000c637c
unsigned __int64 __cdecl -[DLWMieruCipher trafficPatternNoncePrefixLength](DLWMieruCipher *self, SEL a2)
{
  DLWMieruTrafficPattern *v3; // x20
  unsigned __int64 v4; // x21
  DLWMieruTrafficPattern *v5; // x19
  unsigned __int64 v6; // x20
  unsigned __int64 result; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher trafficPattern](self, "trafficPattern"));
  v4 = -[DLWMieruTrafficPattern nonceMinLength](v3, "nonceMinLength");
  objc_release(v3);
  if ( v4 >= 0xC )
    v4 = 12;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher trafficPattern](self, "trafficPattern"));
  v6 = -[DLWMieruTrafficPattern nonceMaxLength](v5, "nonceMaxLength");
  objc_release(v5);
  if ( v6 >= 0xC )
    result = 12;
  else
    result = v6;
  if ( v6 >= v4 && result != v4 )
    return v4 + arc4random_uniform(result - v4 + 1);
  return result;
}
