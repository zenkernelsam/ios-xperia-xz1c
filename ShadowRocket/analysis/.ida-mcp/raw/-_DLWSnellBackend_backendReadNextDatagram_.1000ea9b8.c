// -[DLWSnellBackend backendReadNextDatagram] @ 0x1000ea9b8 size=0xd8
id __cdecl -[DLWSnellBackend backendReadNextDatagram](DLWSnellBackend *self, SEL a2)
{
  unsigned int version; // w8
  void *v4; // x19
  wa_shadowsocks_crypto_s *legacy; // x0
  int v7; // w0
  bool v8; // zf
  id v10; // x0
  int v11; // [xsp+Ch] [xbp-44h] BYREF
  __int128 v12; // [xsp+10h] [xbp-40h] BYREF
  __int128 v13; // [xsp+20h] [xbp-30h]
  __int64 v14; // [xsp+30h] [xbp-20h]

  if ( !-[DLWBackend isDatagram](self, "isDatagram") || (version = self->version, version < 4) )
  {
    v4 = 0;
    return objc_autoreleaseReturnValue(v4);
  }
  v14 = 0;
  v12 = 0u;
  v13 = 0u;
  v11 = 0;
  legacy = self->decryptor.legacy;
  if ( version == 6 )
    v7 = sub_1001597C0(legacy, 0, &v12, &v11, 1);
  else
    v7 = sub_100158104(legacy, 0, &v12, &v11, 1);
  if ( v7 )
    v8 = v11 == 0;
  else
    v8 = 0;
  if ( !v8 || (_QWORD)v13 == 0 )
  {
    v4 = 0;
LABEL_18:
    sub_1000C153C(&v12);
    return objc_autoreleaseReturnValue(v4);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWSnellBackend dataFromUDPBuffer:](self, "dataFromUDPBuffer:", &v12));
  v4 = v10;
  if ( !v10 )
    goto LABEL_18;
  return objc_autoreleaseReturnValue(v4);
}