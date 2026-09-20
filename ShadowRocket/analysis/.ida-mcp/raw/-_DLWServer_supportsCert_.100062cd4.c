// -[DLWServer supportsCert] @ 0x100062cd4
bool __cdecl -[DLWServer supportsCert](DLWServer *self, SEL a2)
{
  NSString *v3; // x19
  unsigned __int8 v4; // w22
  NSString *v5; // x20
  NSString *v6; // x21
  NSString *v7; // x23
  NSString *v8; // x24

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("HTTPS")) )
  {
    v4 = 1;
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("HTTP2")) )
    {
      v4 = 1;
    }
    else
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      if ( -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("SSocks5")) )
      {
        v4 = 1;
      }
      else
      {
        v7 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
        if ( -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("Trojan")) )
        {
          v4 = 1;
        }
        else
        {
          v8 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
          v4 = -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("AnyTLS"));
          objc_release(v8);
        }
        objc_release(v7);
      }
      objc_release(v6);
    }
    objc_release(v5);
  }
  objc_release(v3);
  return v4;
}
