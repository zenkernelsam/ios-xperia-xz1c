// _ZSTD_freeDDict @ 0x1004e08ac
__int64 __fastcall ZSTD_freeDDict(void **a1)
{
  void (__fastcall *v2)(void *); // x21
  void *v3; // x20

  if ( a1 )
  {
    v2 = (void (__fastcall *)(void *))a1[3417];
    v3 = a1[3418];
    if ( *a1 )
    {
      if ( v2 )
      {
        v2(a1[3418]);
LABEL_6:
        ((void (__fastcall *)(void *, void **))v2)(v3, a1);
        return 0;
      }
      free(*a1);
    }
    else if ( v2 )
    {
      goto LABEL_6;
    }
    free(a1);
  }
  return 0;
}
