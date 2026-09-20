// -[DLWServer isLocalChild] @ 0x100064c08
bool __cdecl -[DLWServer isLocalChild](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  NSUInteger v4; // x21
  NSString *v5; // x19
  NSString *v6; // x20

  if ( -[DLWServer isSubscribe](self, "isSubscribe") )
    return 0;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer data](self, "data"));
  v4 = -[NSString length](v3, "length");
  objc_release(v3);
  if ( !v4 )
    return 0;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer data](self, "data"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v5, "lowercaseString"));
  objc_release(v5);
  LOBYTE(v5) = -[NSString hasPrefix:](v6, "hasPrefix:", CFSTR("local://"));
  objc_release(v6);
  return (char)v5;
}
