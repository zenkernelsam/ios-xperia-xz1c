// -[DLWGFWPressBackend doHTTPHandshake:] @ 0x1001ac694 size=0x1d8
void __cdecl -[DLWGFWPressBackend doHTTPHandshake:](DLWGFWPressBackend *self, SEL a2, wa_buf_s *a3)
{
  NSString *v5; // x21
  NSUInteger v6; // x22
  char *v7; // x21
  unsigned int v8; // w25
  NSString *v9; // x23
  int v10; // w0
  int v11; // w22
  char *var4; // x8
  __int64 v13; // x23
  char *v14; // x24
  __darwin_ct_rune_t v15; // w0
  __uint32_t v16; // w0
  __darwin_ct_rune_t v17; // w0
  __uint32_t v18; // w0
  wa_gfw_press_packet_s *v19; // x0
  __int64 v20; // [xsp+10h] [xbp-50h] BYREF

  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
  v6 = -[NSString length](v5, "length");
  objc_release(v5);
  v7 = (char *)&v20 - ((v6 + 28) & 0xFFFFFFFFFFFFFFF0LL);
  v8 = -[DLWBackend port](self, "port");
  v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
  -[NSString UTF8String](objc_retainAutorelease(v9), "UTF8String");
  if ( v8 == 80 )
  {
    v10 = snprintf(v7, v6 + 13, "http://%s");
  }
  else
  {
    -[DLWBackend port](self, "port");
    v10 = snprintf(v7, v6 + 13, "http://%s:%d");
  }
  v11 = v10;
  objc_release(v9);
  var4 = a3->var4;
  v13 = ((_QWORD)var4 << 32) + 0x2C00000000LL;
  v14 = var4 + 45;
  do
  {
    v15 = v14[1];
    if ( v15 < 0 )
      v16 = __maskrune(v15, 0x4000u);
    else
      v16 = _DefaultRuneLocale.__runetype[v15] & 0x4000;
    v13 += (__int64)&_mh_execute_header;
    ++v14;
  }
  while ( !v16 );
  do
  {
    v17 = *v14;
    if ( v17 < 0 )
      v18 = __maskrune(v17, 0x4000u);
    else
      v18 = _DefaultRuneLocale.__runetype[v17] & 0x4000;
    ++v14;
    v13 += (__int64)&_mh_execute_header;
  }
  while ( v18 );
  sub_1000C19F8(a3, v7, v11, (v13 - ((__int64)a3->var4 << 32)) >> 32);
  v19 = (wa_gfw_press_packet_s *)calloc(1u, 0x38u);
  self->packet = v19;
  v19->var0 = 1;
}