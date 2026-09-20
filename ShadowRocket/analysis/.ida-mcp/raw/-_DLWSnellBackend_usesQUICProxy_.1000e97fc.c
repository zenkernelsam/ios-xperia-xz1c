// -[DLWSnellBackend usesQUICProxy] @ 0x1000e97fc size=0x124
bool __cdecl -[DLWSnellBackend usesQUICProxy](DLWSnellBackend *self, SEL a2)
{
  DLWServer *v3; // x19
  DLWServer *v4; // x21
  NSString *v5; // x22
  DLWServer *v6; // x23
  NSString *v7; // x24
  unsigned __int8 v8; // w20

  if ( -[DLWSnellBackend isMux](self, "isMux")
    || !-[DLWBackend isDatagram](self, "isDatagram")
    || !-[DLWBackend quicMatched](self, "quicMatched") )
  {
    return 0;
  }
  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  if ( -[DLWServer udp](v3, "udp") == 2 && self->version == 5 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v4, "obfs"));
    if ( -[NSString length](v5, "length") )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v6, "obfs"));
      v8 = -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("none"));
      objc_release(v7);
      objc_release(v6);
    }
    else
    {
      v8 = 1;
    }
    objc_release(v5);
    objc_release(v4);
  }
  else
  {
    v8 = 0;
  }
  objc_release(v3);
  return v8;
}