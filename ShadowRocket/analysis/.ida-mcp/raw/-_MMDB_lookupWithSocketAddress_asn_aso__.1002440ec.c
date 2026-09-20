// -[MMDB lookupWithSocketAddress:asn:aso:] @ 0x1002440ec
bool __cdecl -[MMDB lookupWithSocketAddress:asn:aso:](MMDB *self, SEL a2, const sockaddr *a3, unsigned int *a4, id *a5)
{
  bool v7; // w20
  int entry_data_list; // w0
  id v10; // x0
  __int64 v11; // [xsp+18h] [xbp-88h] BYREF
  _QWORD v12[5]; // [xsp+20h] [xbp-80h] BYREF
  int v13; // [xsp+4Ch] [xbp-54h] BYREF
  _BYTE v14[8]; // [xsp+50h] [xbp-50h] BYREF
  __int64 v15; // [xsp+58h] [xbp-48h]
  unsigned int v16; // [xsp+70h] [xbp-30h]

  memset(v12, 0, 32);
  MMDB_lookup_sockaddr(v12, &self->db, a3, &v13);
  if ( v13 )
    return 0;
  entry_data_list = MMDB_get_entry_data_list(&v12[1], &v11);
  v7 = entry_data_list == 0;
  if ( entry_data_list )
  {
LABEL_4:
    MMDB_free_entry_data_list(v11);
    return v7;
  }
  if ( a5 && !(unsigned int)MMDB_get_value(&v12[1], v14) )
  {
    if ( v14[0] == 1 )
    {
      v10 = objc_alloc((Class)&OBJC_CLASS___NSString);
      *a5 = objc_autorelease(objc_msgSend(v10, "initWithBytes:length:encoding:", v15, v16, 4, "autonomous_system_organization", 0));
    }
    MMDB_free_entry_data_list(v11);
  }
  if ( a4 && !(unsigned int)MMDB_get_value(&v12[1], v14) )
  {
    if ( v14[0] == 1 )
      *a4 = v15;
    goto LABEL_4;
  }
  return v7;
}
