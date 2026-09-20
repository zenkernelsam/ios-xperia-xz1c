// -[DLWDNSServer skipCertVerify] @ 0x100078808
bool __cdecl -[DLWDNSServer skipCertVerify](DLWDNSServer *self, SEL a2)
{
  NSDictionary *v2; // x19
  id v3; // x20
  unsigned __int8 v4; // w21

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("skip-cert-verify")));
  v4 = (unsigned __int8)objc_msgSend(CFSTR("true"), "isEqualToString:", v3);
  objc_release(v3);
  objc_release(v2);
  return v4;
}
