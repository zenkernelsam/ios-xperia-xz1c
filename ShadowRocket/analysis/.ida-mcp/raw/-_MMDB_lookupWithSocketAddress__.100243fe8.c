// -[MMDB lookupWithSocketAddress:] @ 0x100243fe8
id __cdecl -[MMDB lookupWithSocketAddress:](MMDB *self, SEL a2, const sockaddr *a3)
{
  __CFString *v3; // x19
  id v5; // x0
  __int64 v6; // [xsp+28h] [xbp-78h] BYREF
  _QWORD v7[5]; // [xsp+30h] [xbp-70h] BYREF
  int v8; // [xsp+5Ch] [xbp-44h] BYREF
  _BYTE v9[8]; // [xsp+60h] [xbp-40h] BYREF
  __int64 v10; // [xsp+68h] [xbp-38h]
  unsigned int v11; // [xsp+80h] [xbp-20h]

  memset(v7, 0, 32);
  MMDB_lookup_sockaddr(v7, &self->db, a3, &v8);
  if ( v8 )
    goto LABEL_4;
  if ( (unsigned int)MMDB_get_entry_data_list(&v7[1], &v6) )
  {
    MMDB_free_entry_data_list(v6);
LABEL_4:
    v3 = CFSTR("--");
    return objc_autoreleaseReturnValue(v3);
  }
  if ( (unsigned int)MMDB_get_value(&v7[1], v9) || v9[0] != 1 )
  {
    v3 = CFSTR("--");
  }
  else
  {
    v5 = objc_alloc((Class)&OBJC_CLASS___NSString);
    v3 = (__CFString *)objc_msgSend(v5, "initWithBytes:length:encoding:", v10, v11, 4);
  }
  MMDB_free_entry_data_list(v6);
  return objc_autoreleaseReturnValue(v3);
}
