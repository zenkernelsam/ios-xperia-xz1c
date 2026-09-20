// -[DLWTrojanBackend backendTlsSettings] @ 0x10013f590 size=0x1a8
id __cdecl -[DLWTrojanBackend backendTlsSettings](DLWTrojanBackend *self, SEL a2)
{
  DLWServer *v3; // x19
  unsigned __int8 v4; // w20
  id v5; // x20
  DLWServer *v6; // x20
  id v7; // x19
  DLWBackendAddress *v8; // x22
  wa_address_s *v9; // x23
  DLWServer *v10; // x21
  __int64 v11; // x22
  NSNumber *v12; // x21
  NSNumber *v13; // x21
  NSNumber *v14; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v4 = -[DLWServer mux](v3, "mux");
  objc_release(v3);
  if ( (v4 & 1) != 0 )
  {
    v5 = 0;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWServer backendTlsSettings](v6, "backendTlsSettings"));
    objc_release(v6);
    if ( (-[DLWBackend flags](self, "flags") & 8) != 0 )
    {
      v5 = objc_msgSend(v7, "mutableCopy");
      v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
      v9 = -[DLWBackendAddress address](v8, "address");
      objc_release(v8);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v11 = *((_QWORD *)-[DLWServer settings](v10, "settings") + 3) + v9->var6;
      objc_release(v10);
      v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 1));
      objc_msgSend(v5, "setObject:forKey:", v12, CFSTR("GCDAsyncSocketXTLSVersion"));
      objc_release(v12);
      v13 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
      objc_msgSend(v5, "setObject:forKey:", v13, CFSTR("GCDAsyncSocketXTLSReadOffset"));
      objc_release(v13);
      v14 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLong:", v11 + 5));
      objc_msgSend(v5, "setObject:forKey:", v14, CFSTR("GCDAsyncSocketXTLSWriteOffset"));
      objc_release(v14);
    }
    else
    {
      v5 = objc_retain(v7);
    }
    objc_release(v7);
  }
  return objc_autoreleaseReturnValue(v5);
}