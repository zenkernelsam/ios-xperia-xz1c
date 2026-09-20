// -[DLWServer supportsL3] @ 0x100065670
bool __cdecl -[DLWServer supportsL3](DLWServer *self, SEL a2)
{
  NSString *v3; // x19
  unsigned __int8 v4; // w21
  NSString *v5; // x20
  NSString *v6; // x22
  NSString *v7; // x23

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("WireGuard")) )
  {
    v4 = 1;
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("OpenConnect")) )
    {
      v4 = 1;
    }
    else
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      if ( -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("MASQUE")) )
      {
        v4 = 1;
      }
      else
      {
        v7 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
        v4 = -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("Tailscale"));
        objc_release(v7);
      }
      objc_release(v6);
    }
    objc_release(v5);
  }
  objc_release(v3);
  return v4;
}
