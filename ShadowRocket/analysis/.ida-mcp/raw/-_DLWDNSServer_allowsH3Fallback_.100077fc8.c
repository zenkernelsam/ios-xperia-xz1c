// -[DLWDNSServer allowsH3Fallback] @ 0x100077fc8
bool __cdecl -[DLWDNSServer allowsH3Fallback](DLWDNSServer *self, SEL a2)
{
  NSDictionary *v2; // x20
  id v3; // x19
  unsigned int v4; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("h3-fallback")));
  objc_release(v2);
  if ( v3 )
    v4 = (unsigned int)objc_msgSend(CFSTR("false"), "isEqualToString:", v3) ^ 1;
  else
    LOBYTE(v4) = 1;
  objc_release(v3);
  return v4;
}
