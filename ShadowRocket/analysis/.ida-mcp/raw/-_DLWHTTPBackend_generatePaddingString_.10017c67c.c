// -[DLWHTTPBackend generatePaddingString] @ 0x10017c67c size=0xc8
id __cdecl -[DLWHTTPBackend generatePaddingString](DLWHTTPBackend *self, SEL a2)
{
  uint32_t v2; // w19
  uint32_t v3; // w0
  __int64 v4; // x8
  unsigned __int64 v5; // x9
  __int64 v6; // x19
  _BYTE v8[16]; // [xsp+18h] [xbp-38h] BYREF
  __int64 v9; // [xsp+28h] [xbp-28h] BYREF

  v2 = arc4random_uniform(0x10u);
  v3 = arc4random();
  v4 = 0;
  v5 = v3;
  do
  {
    v8[v4] = asc_100680DB9[v5 & 0xF];
    v5 >>= 4;
    ++v4;
  }
  while ( v4 != 16 );
  v6 = v2 + 16;
  __memset_chk(&v9, 126, v6 - 16, 16);
  return objc_autoreleaseReturnValue(
           objc_retainAutoreleasedReturnValue(
             +[NSString stringWithFormat:](
               &OBJC_CLASS___NSString,
               "stringWithFormat:",
               CFSTR("Padding:%.*s\r\n"),
               v6,
               v8)));
}