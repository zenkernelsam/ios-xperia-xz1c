// -[DLWServer isVirtual] @ 0x100064934
bool __cdecl -[DLWServer isVirtual](DLWServer *self, SEL a2)
{
  NSString *v2; // x22
  NSString *v4; // x19
  NSString *v5; // x20
  NSUInteger v6; // x23
  unsigned __int8 v7; // w21
  NSString *v8; // x24

  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v4, "isEqualToString:", CFSTR("Subscribe")) )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
    v6 = -[NSString length](v5, "length");
    if ( v6
      || (v2 = objc_retainAutoreleasedReturnValue(-[DLWServer data](self, "data")),
          !-[NSString isEqualToString:](v2, "isEqualToString:", CFSTR("#virtual"))) )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
      v7 = -[NSString hasPrefix:](v8, "hasPrefix:", CFSTR("local://"));
      objc_release(v8);
      if ( v6 )
      {
LABEL_8:
        objc_release(v5);
        goto LABEL_9;
      }
    }
    else
    {
      v7 = 1;
    }
    objc_release(v2);
    goto LABEL_8;
  }
  v7 = 0;
LABEL_9:
  objc_release(v4);
  return v7;
}
