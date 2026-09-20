// -[DLWServerGroup isSubscribe] @ 0x10005dc64
bool __cdecl -[DLWServerGroup isSubscribe](DLWServerGroup *self, SEL a2)
{
  NSArray *v3; // x20
  NSUInteger v4; // x21
  NSArray *v5; // x19
  id v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerGroup servers](self, "servers"));
  v4 = -[NSArray count](v3, "count");
  objc_release(v3);
  if ( !v4 )
    return 0;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerGroup servers](self, "servers"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSArray firstObject](v5, "firstObject"));
  objc_release(v5);
  LOBYTE(v5) = (unsigned __int8)objc_msgSend(v6, "isSubscribe");
  objc_release(v6);
  return (char)v5;
}
