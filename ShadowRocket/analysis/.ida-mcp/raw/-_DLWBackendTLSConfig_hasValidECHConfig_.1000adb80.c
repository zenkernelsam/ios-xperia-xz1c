// -[DLWBackendTLSConfig hasValidECHConfig] @ 0x1000adb80
bool __cdecl -[DLWBackendTLSConfig hasValidECHConfig](DLWBackendTLSConfig *self, SEL a2)
{
  id v3; // x19
  unsigned int v4; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKey:](self->_dict, "objectForKey:", CFSTR("GCDAsyncSocketSSLECHConfig")));
  if ( objc_msgSend(v3, "length") )
    v4 = !-[DLWBackendTLSConfig isECHExpired](self, "isECHExpired");
  else
    LOBYTE(v4) = 0;
  objc_release(v3);
  return v4;
}
