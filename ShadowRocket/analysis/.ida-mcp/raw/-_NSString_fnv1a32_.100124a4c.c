// -[NSString fnv1a32] @ 0x100124a4c
unsigned int __cdecl -[NSString fnv1a32](NSString *self, SEL a2)
{
  unsigned int v3; // w19
  const char *v4; // x20
  __int64 v5; // x0
  const char *v6; // x8
  int v7; // t1

  v3 = -2128831035;
  v4 = -[NSString UTF8String](objc_retainAutorelease(self), "UTF8String");
  v5 = -[NSString length](self, "length");
  if ( v5 >= 1 )
  {
    v6 = &v4[v5];
    do
    {
      v7 = *(unsigned __int8 *)v4++;
      v3 = 16777619 * (v3 ^ v7);
    }
    while ( v4 < v6 );
  }
  return v3;
}
