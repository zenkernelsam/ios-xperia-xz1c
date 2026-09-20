// -[DLWDNSServer idleTimeout] @ 0x100078cc8
int __cdecl -[DLWDNSServer idleTimeout](DLWDNSServer *self, SEL a2)
{
  NSDictionary *v2; // x20
  id v3; // x19
  int v4; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("idle")));
  objc_release(v2);
  if ( !v3 || (v4 = (unsigned int)objc_msgSend(v3, "intValue"), v4 <= 0) )
    v4 = 60;
  objc_release(v3);
  return v4;
}
