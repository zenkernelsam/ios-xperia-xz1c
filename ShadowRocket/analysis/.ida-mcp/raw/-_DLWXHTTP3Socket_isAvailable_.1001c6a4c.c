// -[DLWXHTTP3Socket isAvailable] @ 0x1001c6a4c
bool __cdecl -[DLWXHTTP3Socket isAvailable](DLWXHTTP3Socket *self, SEL a2)
{
  DLWXHTTPConfig *v3; // x20
  unsigned int v4; // w21
  DLWXHTTP3Socket *v5; // x20
  DLWXHTTP3Socket *v6; // x21
  unsigned __int8 v7; // w19
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWXHTTP3Socket;
  if ( !-[DLWXHTTPSocket isAvailable](&v9, "isAvailable") )
    return 0;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v4 = -[DLWXHTTPConfig isPacketUp](v3, "isPacketUp");
  objc_release(v3);
  if ( !v4 )
    return 1;
  if ( !-[DLWXHTTP3Socket isH3HealthyForReuse](self, "isH3HealthyForReuse") )
    return 0;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket downloadSocket](self, "downloadSocket"));
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket downloadSocket](self, "downloadSocket"));
    v7 = -[DLWXHTTP3Socket isH3HealthyForReuse](v6, "isH3HealthyForReuse");
    objc_release(v6);
  }
  else
  {
    v7 = 1;
  }
  objc_release(v5);
  return v7;
}
