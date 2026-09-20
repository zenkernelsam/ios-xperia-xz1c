// -[DLWXHTTP2Socket count] @ 0x1000c128c
unsigned __int64 __cdecl -[DLWXHTTP2Socket count](DLWXHTTP2Socket *self, SEL a2)
{
  NSMutableDictionary *v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket map](self, "map"));
  v3 = -[NSMutableDictionary count](v2, "count");
  objc_release(v2);
  return (unsigned __int64)v3;
}
