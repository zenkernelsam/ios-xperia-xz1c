// -[DLWServerManager addServer:] @ 0x100070164
void __cdecl -[DLWServerManager addServer:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x21
  NSArray *v5; // x20
  id v6; // [xsp+0h] [xbp-30h] BYREF

  if ( a3 )
  {
    v6 = a3;
    v4 = objc_retain(a3);
    v5 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v6, 1));
    objc_release(v4);
    -[DLWServerManager addServers:](self, "addServers:", v5, v6);
    objc_release(v5);
  }
}
