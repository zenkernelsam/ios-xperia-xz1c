// -[DLWBackendTLSConfig isECHExpired] @ 0x1000adb14
bool __cdecl -[DLWBackendTLSConfig isECHExpired](DLWBackendTLSConfig *self, SEL a2)
{
  id v2; // x0
  void *v3; // x19
  CFAbsoluteTime v4; // d0
  bool v5; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKey:](self->_dict, "objectForKey:", CFSTR("GCDAsyncSocketSSLECHConfigTTL")));
  v3 = v2;
  if ( v2 )
  {
    objc_msgSend(v2, "doubleValue");
    v5 = v4 < CFAbsoluteTimeGetCurrent();
  }
  else
  {
    v5 = 0;
  }
  objc_release(v3);
  return v5;
}
