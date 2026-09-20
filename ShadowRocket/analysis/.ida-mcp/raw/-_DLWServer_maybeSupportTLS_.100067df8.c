// -[DLWServer maybeSupportTLS] @ 0x100067df8
bool __cdecl -[DLWServer maybeSupportTLS](DLWServer *self, SEL a2)
{
  bool result; // w0
  NSDictionary *v4; // x20
  id v5; // x21
  unsigned int v6; // w22
  int v7; // w8

  if ( (unsigned __int8)*(_DWORD *)&self->support >> 6 )
    return (unsigned __int8)*(_DWORD *)&self->support >> 6 == 2;
  if ( -[DLWServer supportsBackendTLS](self, "supportsBackendTLS")
    || (v4 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam")),
        v5 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", CFSTR("tls"))),
        v6 = (unsigned int)objc_msgSend(v5, "boolValue"),
        objc_release(v5),
        objc_release(v4),
        v6) )
  {
    v7 = 128;
    result = 1;
  }
  else
  {
    result = 0;
    v7 = 64;
  }
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFFFFFF3F | v7;
  return result;
}
