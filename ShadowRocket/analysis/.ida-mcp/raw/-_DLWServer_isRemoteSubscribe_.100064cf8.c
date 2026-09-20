// -[DLWServer isRemoteSubscribe] @ 0x100064cf8
bool __cdecl -[DLWServer isRemoteSubscribe](DLWServer *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x21
  unsigned __int8 v5; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("Subscribe")) )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
    v5 = -[NSString isSubscribeURL](v4, "isSubscribeURL");
    objc_release(v4);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v3);
  return v5;
}
