// -[DLWServer supportsCloud] @ 0x100064b60
bool __cdecl -[DLWServer supportsCloud](DLWServer *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x20
  NSString *v5; // x22
  bool v6; // w21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer data](self, "data"));
  if ( -[NSString length](v3, "length") )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWServer data](self, "data"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v4, "lowercaseString"));
    if ( -[NSString hasPrefix:](v5, "hasPrefix:", CFSTR("local://")) )
      v6 = 1;
    else
      v6 = -[DLWServer isSubscribe](self, "isSubscribe");
    objc_release(v5);
    objc_release(v4);
  }
  else
  {
    v6 = 1;
  }
  objc_release(v3);
  return v6;
}
