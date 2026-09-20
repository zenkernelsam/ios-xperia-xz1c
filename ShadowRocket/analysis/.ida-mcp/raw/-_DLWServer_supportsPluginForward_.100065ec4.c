// -[DLWServer supportsPluginForward] @ 0x100065ec4
bool __cdecl -[DLWServer supportsPluginForward](DLWServer *self, SEL a2)
{
  NSString *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v3 = -[NSString isEqualToString:](v2, "isEqualToString:", CFSTR("shadow-tls"));
  objc_release(v2);
  return v3;
}
