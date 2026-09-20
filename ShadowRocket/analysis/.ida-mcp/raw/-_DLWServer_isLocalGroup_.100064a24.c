// -[DLWServer isLocalGroup] @ 0x100064a24
bool __cdecl -[DLWServer isLocalGroup](DLWServer *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x20
  unsigned __int8 v5; // w21
  NSString *v6; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("Subscribe")) )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
    if ( -[NSString length](v4, "length") )
    {
      v5 = 0;
    }
    else
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWServer data](self, "data"));
      v5 = -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("#virtual"));
      objc_release(v6);
    }
    objc_release(v4);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v3);
  return v5;
}
