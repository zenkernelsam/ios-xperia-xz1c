// -[DLWDNSServer keepAliveTimeout] @ 0x100078c5c
int __cdecl -[DLWDNSServer keepAliveTimeout](DLWDNSServer *self, SEL a2)
{
  NSDictionary *v2; // x20
  id v3; // x19
  int v4; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("keepalive")));
  objc_release(v2);
  if ( v3 )
    v4 = (unsigned int)objc_msgSend(v3, "intValue");
  else
    v4 = 0;
  objc_release(v3);
  return v4;
}
