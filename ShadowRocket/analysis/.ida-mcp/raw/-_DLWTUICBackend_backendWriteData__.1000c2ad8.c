// -[DLWTUICBackend backendWriteData:] @ 0x1000c2ad8 size=0x440
id __cdecl -[DLWTUICBackend backendWriteData:](DLWTUICBackend *self, SEL a2, id a3)
{
  NSData *v4; // x19
  DLWBackendAddress *v5; // x22
  wa_address_s *v6; // x21
  NSData *v7; // x0
  unsigned __int64 v8; // x25
  __int64 v9; // x23
  char *v10; // x0
  __int64 var6; // x9
  unsigned int pkt_id; // w10
  unsigned __int64 v13; // x26
  char *v14; // x0
  unsigned __int64 v15; // x9
  unsigned __int64 v16; // x24
  NSData *v17; // x20
  NSData *v18; // x19
  unsigned int v20; // [xsp+4h] [xbp-8Ch] BYREF
  __int16 v21; // [xsp+8h] [xbp-88h] BYREF
  char v22; // [xsp+Bh] [xbp-85h] BYREF
  __int16 v23; // [xsp+Ch] [xbp-84h] BYREF
  unsigned __int8 v24; // [xsp+Fh] [xbp-81h] BYREF
  __int128 v25; // [xsp+10h] [xbp-80h] BYREF
  __int128 v26; // [xsp+20h] [xbp-70h]
  __int64 v27; // [xsp+30h] [xbp-60h]

  v4 = (NSData *)objc_retain(a3);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v27 = 0;
    v25 = 0u;
    v26 = 0u;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    v6 = -[DLWBackendAddress address](v5, "address");
    objc_release(v5);
    if ( self->version == 5 )
    {
      LOWORD(v20) = bswap32(self->spec.v5.assoc_id) >> 16;
      v8 = 1150LL - v6->var6;
      v24 = 1;
      if ( v8 >= -[NSData length](v4, "length") )
      {
        v9 = 10;
      }
      else
      {
        v24 = (-[NSData length](v4, "length") - v8) / 0x47D + 2;
        v9 = 10LL * v24;
      }
      v10 = -[NSData length](v4, "length");
      var6 = v6->var6;
      pkt_id = self->spec.v5.pkt_id;
      self->spec.v5.pkt_id = pkt_id + 1;
      v23 = bswap32(pkt_id) >> 16;
      v22 = 0;
      sub_1000C14E4(&v25, &v10[v9 + var6]);
      if ( -[NSData length](v4, "length") )
      {
        v13 = 0;
        do
        {
          v14 = -[NSData length](v4, "length");
          if ( v22 )
            v15 = 1149;
          else
            v15 = v8;
          if ( v15 >= (unsigned __int64)&v14[-v13] )
            v16 = (unsigned __int64)&v14[-v13];
          else
            v16 = v15;
          v21 = bswap32(v16) >> 16;
          sub_1000C15A0(&v25, "\x05", 1);
          sub_1000C15A0(&v25, "\x02", 1);
          sub_1000C15A0(&v25, &v20, 2);
          sub_1000C15A0(&v25, &v23, 2);
          sub_1000C15A0(&v25, &v24, 1);
          sub_1000C15A0(&v25, &v22, 1);
          sub_1000C15A0(&v25, &v21, 2);
          if ( v22 )
            sub_1000C15A0(&v25, "\xFF", 1);
          else
            -[DLWTUICBackend appendAddressToBuffer:](self, "appendAddressToBuffer:", &v25);
          sub_1000C15A0(&v25, (char *)-[NSData bytes](objc_retainAutorelease(v4), "bytes") + v13, v16);
          v13 += v16;
          ++v22;
        }
        while ( v13 < -[NSData length](v4, "length") );
      }
    }
    else
    {
      if ( self->version )
      {
        v23 = bswap32((unsigned int)-[NSData length](v4, "length")) >> 16;
        v20 = bswap32(self->spec.v4.assoc_id);
        sub_1000C14E4(&v25, (char *)-[NSData length](v4, "length") + v6->var6 + 8);
        sub_1000C15A0(&v25, "\x04", 1);
        sub_1000C15A0(&v25, "\x02", 1);
        sub_1000C15A0(&v25, &v20, 4);
        sub_1000C15A0(&v25, &v23, 2);
        -[DLWTUICBackend appendAddressToBuffer:](self, "appendAddressToBuffer:", &v25);
      }
      else
      {
        LOWORD(v20) = bswap32((unsigned int)-[NSData length](v4, "length")) >> 16;
        if ( -[DLWTUICBackend handshaked](self, "handshaked") )
        {
          sub_1000C14E4(&v25, (char *)-[NSData length](v4, "length") + v6->var6 + 2);
        }
        else
        {
          -[DLWTUICBackend setHandshaked:](self, "setHandshaked:", 1);
          sub_1000C14E4(&v25, (char *)-[NSData length](v4, "length") + 2 * v6->var6 + 3);
          sub_1000C15A0(&v25, "\x03", 1);
          -[DLWTUICBackend appendAddressToBuffer:](self, "appendAddressToBuffer:", &v25);
        }
        -[DLWTUICBackend appendAddressToBuffer:](self, "appendAddressToBuffer:", &v25);
        sub_1000C15A0(&v25, &v20, 2);
      }
      sub_1000C15A0(&v25, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
    }
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v27,
              (_QWORD)v26,
              1));
    objc_release(v4);
    v7 = v17;
  }
  else
  {
    v7 = v4;
  }
  v18 = objc_retain(v7);
  objc_release(v18);
  return objc_autoreleaseReturnValue(v18);
}