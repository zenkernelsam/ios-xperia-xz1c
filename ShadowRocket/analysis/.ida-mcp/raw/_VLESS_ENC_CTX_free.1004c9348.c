// _VLESS_ENC_CTX_free @ 0x1004c9348
void __fastcall VLESS_ENC_CTX_free(__int64 a1)
{
  unsigned int v2; // w8
  unsigned int v3; // w8
  void *v4; // x0
  unsigned __int64 v5; // x20
  __int64 v6; // x21

  if ( a1 )
  {
    do
    {
      v2 = __ldaxr((unsigned int *)a1);
      v3 = v2 - 1;
    }
    while ( __stlxr(v3, (unsigned int *)a1) );
    if ( !v3 )
    {
      v4 = *(void **)(a1 + 8);
      if ( v4 )
      {
        if ( *(_QWORD *)(a1 + 16) )
        {
          v5 = 0;
          v6 = 8;
          do
          {
            free(*(void **)(*(_QWORD *)(a1 + 8) + v6));
            ++v5;
            v6 += 6264;
          }
          while ( v5 < *(_QWORD *)(a1 + 16) );
          v4 = *(void **)(a1 + 8);
        }
        free(v4);
      }
      sub_1002DC078(a1 + 324, 64);
      sub_1002DC078(a1 + 388, 16);
      pthread_mutex_destroy((pthread_mutex_t *)(a1 + 256));
      sub_1002DC078(a1, 416);
      free((void *)a1);
    }
  }
}
