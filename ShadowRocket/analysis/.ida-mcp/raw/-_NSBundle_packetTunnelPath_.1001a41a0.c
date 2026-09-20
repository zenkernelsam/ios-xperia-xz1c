// -[NSBundle packetTunnelPath] @ 0x1001a41a0 size=0x70
id __cdecl -[NSBundle packetTunnelPath](NSBundle *self, SEL a2)
{
  NSBundle *v2; // x19
  NSString *v3; // x20
  NSString *v4; // x19

  v2 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSBundle builtInPlugInsPath](v2, "builtInPlugInsPath"));
  objc_release(v2);
  v4 = objc_retainAutoreleasedReturnValue(-[NSString stringByAppendingPathComponent:](v3, "stringByAppendingPathComponent:", CFSTR("PacketTunnel.appex")));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}