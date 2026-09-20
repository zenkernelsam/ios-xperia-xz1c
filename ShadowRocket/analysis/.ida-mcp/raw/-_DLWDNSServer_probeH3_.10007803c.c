// -[DLWDNSServer probeH3] @ 0x10007803c
bool __cdecl -[DLWDNSServer probeH3](DLWDNSServer *self, SEL a2)
{
  NSDictionary *v2; // x19
  id v3; // x20
  unsigned __int8 v4; // w21

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("h3")));
  v4 = (unsigned __int8)objc_msgSend(CFSTR("true"), "isEqualToString:", v3);
  objc_release(v3);
  objc_release(v2);
  return v4;
}
