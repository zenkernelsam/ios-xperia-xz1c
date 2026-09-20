// -[DLWXHTTP3Socket count] @ 0x1001c6e2c
unsigned __int64 __cdecl -[DLWXHTTP3Socket count](DLWXHTTP3Socket *self, SEL a2)
{
  NSMutableDictionary *v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket map](self, "map"));
  v3 = -[NSMutableDictionary count](v2, "count");
  objc_release(v2);
  return (unsigned __int64)v3;
}
