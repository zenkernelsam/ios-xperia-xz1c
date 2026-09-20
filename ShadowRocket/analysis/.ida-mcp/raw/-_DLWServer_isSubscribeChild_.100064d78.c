// -[DLWServer isSubscribeChild] @ 0x100064d78
bool __cdecl -[DLWServer isSubscribeChild](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  NSUInteger v4; // x21
  NSString *v5; // x19
  unsigned __int8 v6; // w20

  if ( -[DLWServer isSubscribe](self, "isSubscribe") )
    return 0;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer data](self, "data"));
  v4 = -[NSString length](v3, "length");
  objc_release(v3);
  if ( !v4 )
    return 0;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer data](self, "data"));
  v6 = -[NSString isSubscribeChildURL](v5, "isSubscribeChildURL");
  objc_release(v5);
  return v6;
}
