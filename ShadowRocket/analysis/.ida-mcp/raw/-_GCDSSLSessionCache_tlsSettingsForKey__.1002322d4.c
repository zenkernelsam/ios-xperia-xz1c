// -[GCDSSLSessionCache tlsSettingsForKey:] @ 0x1002322d4 size=0xac
id __cdecl -[GCDSSLSessionCache tlsSettingsForKey:](GCDSSLSessionCache *self, SEL a2, id a3)
{
  id v4; // x19
  GCDOpenSSLSettings *v5; // x21
  GCDOpenSSLSettings *v6; // x21
  __CFString *v7; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[GCDSSLSessionCache settings](self, "settings"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[GCDSSLSessionCache settings](self, "settings"));
    v7 = objc_retainAutoreleasedReturnValue(-[GCDOpenSSLSettings tlsSettingsForKey:](v6, "tlsSettingsForKey:", v4));
    objc_release(v6);
  }
  else if ( (unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("cert_compression")) )
  {
    v7 = CFSTR("zlib");
  }
  else
  {
    v7 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}